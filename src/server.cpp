#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <windows.h>
#include <string>
#include <map>
#include <utility>

#include "assertive.h"
#include "md4.h"
#include "q_import.h"
#include "profile.h"
#include "mysql/mysql.h"
#include "p4/clientapi.h"
#include "server.h"

#define FILE_PATH_SERVER "C:\\trees\\cod3-pc\\cod3-modtools\\src\\asset_manager\\asset_manager\\server.cpp"

enum QueryType {
	QUERY_ALL = 0,
	QUERY_ANY = 1
};

struct Checksum128 {
	unsigned int value[4];
};

struct ServerGlob {
	MYSQL mysql;
	ConvertValue *import;
	char assetName[256];
	Checksum128 crc;
	int gdfVersion;
	bool cachingAsset;
	char baseDir[MAX_PATH];
	char gameDir[MAX_PATH];
	char assetId[32];
	char targetFileId[32];
	char sourceFileId[32];
	unsigned int fetchedTargetIdHash[65536];
	std::string sourceFileRefsQuery;
	int sourceFileRefCount;
	std::string targetFileRefsQuery;
	int targetFileRefCount;
};

typedef std::pair<std::string, std::string> SourceFileKey;
typedef std::pair<std::string, std::pair<unsigned int, unsigned int> > TargetFileKey;

std::string g_cacheSqlServer;
std::string g_cacheSqlDb;
std::string g_cacheFilePath;
std::string g_cacheAcceptablePrefix;

bool serverInited;
ServerGlob serverGlob;
ClientApi client;
std::map<std::string, std::string> p4VersionCache;
std::map<SourceFileKey, unsigned int> sourceFileIdCache;
std::map<TargetFileKey, unsigned int> targetFileIdCache;

static unsigned int BlockChecksum32(const void *buffer, unsigned int length) {
	return Com_BlockChecksumKey32(buffer, length, 0);
}

void Server_StrCpyFixSlashes(char *tgt, const char *src) {
#line 111 FILE_PATH_SERVER
	assert(tgt);
#line 112 FILE_PATH_SERVER
	assert(src);
	unsigned char c;
	do {
		c = *src;
		*tgt = (c == '\\') ? '/' : c;
		tgt++;
		src++;
	} while (c);
}

const char *Server_Checksum128ToString(const Checksum128 *crc) {
	static char buf[33];
	sprintf(buf, "%08x%08x%08x%08x", crc->value[0], crc->value[1], crc->value[2], crc->value[3]);
	return buf;
}

static bool Server_GetFileCrcAndLength(const char *path, unsigned int *outCrc32, Checksum128 *outCrc128, unsigned int *outLength) {
#line 142 FILE_PATH_SERVER
	assert(path);
	FILE *fp = fopen(path, "rb");
	if (!fp) {
		return false;
	}
	fseek(fp, 0, SEEK_END);
	unsigned int length = ftell(fp);
#line 150 FILE_PATH_SERVER
	assert(static_cast< unsigned int >( ftell( fp ) ) == length);
	fseek(fp, 0, SEEK_SET);
	void *buf = malloc(length);
	if (!buf) {
		fclose(fp);
		return false;
	}
	size_t readCount = fread(buf, length, 1, fp);
	fclose(fp);
	if (readCount != 1) {
		free(buf);
		return false;
	}
	if (outLength) {
		*outLength = length;
	}
	ProfBegin(PROF_SERVER_CHECKSUM);
	if (outCrc32) {
		*outCrc32 = BlockChecksum32(buf, length);
	}
	if (outCrc128) {
		Checksum128 crc;
		Com_BlockChecksum128(buf, length, 0, crc.value);
		*outCrc128 = crc;
	}
	ProfEnd();
	free(buf);
	return true;
}

static bool Server_Init() {
	Error e;
	if (!serverInited) {
		memset(&serverGlob, 0, sizeof(serverGlob));
		printf("Connecting to cache servers...\n");
		ProfBegin(PROF_SERVER_SQL);
		if (!mysql_init(&serverGlob.mysql)) {
			ProfEnd();
			return false;
		}
#line 206 FILE_PATH_SERVER
		assert(g_cacheSqlServer.length());
#line 207 FILE_PATH_SERVER
		assert(g_cacheSqlDb.length());
		if (!mysql_real_connect(&serverGlob.mysql, g_cacheSqlServer.c_str(), "assetdb", NULL, g_cacheSqlDb.c_str(), 0, NULL, 0)) {
			ProfEnd();
			return false;
		}
		ProfEnd();
		ProfBegin(PROF_SERVER_PERFORCE);
		client.Init(&e);
		ProfEnd();
		if (e.Test()) {
			return false;
		}
		p4VersionCache.clear();
		sourceFileIdCache.clear();
		targetFileIdCache.clear();
		serverInited = true;
	}
	return true;
}

void Server_Shutdown() {
	Error e;
	if (serverInited) {
		ProfBegin(PROF_SERVER_SQL);
		mysql_close(&serverGlob.mysql);
		ProfEnd();
		ProfBegin(PROF_SERVER_PERFORCE);
		client.Final(&e);
		ProfEnd();
		serverInited = false;
	}
}

static void Server_AssetChecksumGet(int crcKey) {
	std::string str;
#line 260 FILE_PATH_SERVER
	assert(serverGlob.import);
	str = serverGlob.import->GetName();
	str += "\x01";
	for (const char *key = serverGlob.import->GetNextKey(NULL); key; key = serverGlob.import->GetNextKey(key)) {
		const char *val = serverGlob.import->GetValue(key)->GetString();
		str += key;
		str += "\x01";
		str += val;
		str += "\x01";
	}
	const char *cstr = str.c_str();
	int len = strlen(cstr);
	ProfBegin(PROF_SERVER_CHECKSUM);
	Com_BlockChecksum128(cstr, len + 1, crcKey, serverGlob.crc.value);
	ProfEnd();
}

static bool Server_Query(QueryType queryType, bool (*func)(MYSQL_ROW), const char *format, ...) {
	char query[65536];
#line 296 FILE_PATH_SERVER
	assert(func);
#line 297 FILE_PATH_SERVER
	assert(format);
	va_list argptr;
	va_start(argptr, format);
	int len = _vsnprintf(query, sizeof(query), format, argptr);
	va_end(argptr);
	if (len == -1) {
		printf("Maximum query size exceeded.");
		return false;
	}
	ProfBegin(PROF_SERVER_SQL);
	if (mysql_query(&serverGlob.mysql, query)) {
		printf("mysql_query error: %s\n", mysql_error(&serverGlob.mysql));
		ProfEnd();
		return false;
	}
	MYSQL_RES *res = mysql_store_result(&serverGlob.mysql);
	if (!res) {
		printf("mysql_store_result error: %s\n", mysql_error(&serverGlob.mysql));
		ProfEnd();
		return false;
	}
	bool earlyOut = (queryType == QUERY_ANY);
	MYSQL_ROW row;
	while ((row = mysql_fetch_row(res)) != NULL) {
		if (func(row) == earlyOut) {
			mysql_free_result(res);
			ProfEnd();
			return earlyOut;
		}
	}
	mysql_free_result(res);
	ProfEnd();
	return !earlyOut;
}

static int Server_QueryAffect(const char *format, ...) {
	char query[65536];
#line 357 FILE_PATH_SERVER
	assert(format);
	va_list argptr;
	va_start(argptr, format);
	int len = _vsnprintf(query, sizeof(query), format, argptr);
	va_end(argptr);
	if (len == -1) {
		printf("Maximum query size exceeded.");
		return 0;
	}
	ProfBegin(PROF_SERVER_SQL);
	if (mysql_query(&serverGlob.mysql, query)) {
		printf("mysql_query error: %s\n", mysql_error(&serverGlob.mysql));
		ProfEnd();
		return 0;
	}
	int affected = (int)mysql_affected_rows(&serverGlob.mysql);
	ProfEnd();
	return affected;
}

static bool Server_GetLastInsertId(char *resultId) {
#line 392 FILE_PATH_SERVER
	assert(resultId);
	ProfBegin(PROF_SERVER_SQL);
	if (mysql_query(&serverGlob.mysql, "SELECT LAST_INSERT_ID();")) {
		printf("mysql_query error: %s\n", mysql_error(&serverGlob.mysql));
		ProfEnd();
		return false;
	}
	MYSQL_RES *res = mysql_store_result(&serverGlob.mysql);
	if (!res) {
		printf("mysql_store_result error: %s\n", mysql_error(&serverGlob.mysql));
		ProfEnd();
		return false;
	}
	MYSQL_ROW row = mysql_fetch_row(res);
	if (!row) {
		mysql_free_result(res);
		ProfEnd();
		return false;
	}
	strcpy(resultId, row[0]);
	mysql_free_result(res);
	ProfEnd();
	return true;
}

static bool Server_AddSourceFile(MYSQL_ROW row) {
	char fullPath[MAX_PATH];
#line 435 FILE_PATH_SERVER
	assert(row);
	sprintf(fullPath, "%s%s", serverGlob.baseDir, row[0]);
	serverGlob.import->AddSourceFile(fullPath);
	return true;
}

static bool Server_AddCachedAssetSourceFilesToImport(const char *version) {
#line 445 FILE_PATH_SERVER
	assert(version);
	return Server_Query(
		QUERY_ALL,
		Server_AddSourceFile,
		"SELECT sourceFiles.name FROM sourceFiles, sourceFileRefs WHERE sourceFileRefs.assetId='%s' AND sourceFileRefs.sourceFileId=sourceFiles.id;",
		version);
}

static void Server_BuildServerPathFromTargetFileId(char *outPath, const char *inId) {
#line 453 FILE_PATH_SERVER
	assert(outPath);
#line 454 FILE_PATH_SERVER
	assert(inId);
	sprintf(outPath, "%s%s", g_cacheFilePath.c_str(), inId);
}

static bool Server_FindPosInFetchedTargetIdHash(unsigned int targetId, unsigned int *outPosition) {
	unsigned int position = targetId & 0xFFFF;
	while (serverGlob.fetchedTargetIdHash[position]) {
		if (targetId + 1 == serverGlob.fetchedTargetIdHash[position]) {
			*outPosition = position;
			return true;
		}
		position = (position + 0x101) & 0xFFFF;
	}
	*outPosition = position;
	return false;
}

static void Server_AddToFetchedTargetIdHash(unsigned int position, unsigned int targetId) {
#line 490 FILE_PATH_SERVER
	assert(serverGlob.fetchedTargetIdHash[position] == 0);
	serverGlob.fetchedTargetIdHash[position] = targetId + 1;
}

static bool Server_TouchFile(const char *path) {
	FILETIME ft;
	HANDLE h = CreateFileA(path, GENERIC_ALL, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (h == INVALID_HANDLE_VALUE) {
		return false;
	}
	GetSystemTimeAsFileTime(&ft);
	if (!SetFileTime(h, &ft, &ft, &ft)) {
		return false;
	}
	if (!CloseHandle(h)) {
		return false;
	}
	return true;
}

static bool Server_FetchTargetFile(MYSQL_ROW row) {
	char localPath[MAX_PATH];
	char serverPath[MAX_PATH];
#line 532 FILE_PATH_SERVER
	assert(row);
#line 533 FILE_PATH_SERVER
	assert(row[0]);
#line 534 FILE_PATH_SERVER
	assert(row[1]);
	sprintf(localPath, "%s%s", serverGlob.baseDir, row[0]);
	unsigned int targetId = atoi(row[1]);
	unsigned int position;
	if (Server_FindPosInFetchedTargetIdHash(targetId, &position)) {
		if (!Server_TouchFile(localPath)) {
			return false;
		}
	} else {
		Server_BuildServerPathFromTargetFileId(serverPath, row[1]);
		ProfBegin(PROF_SERVER_FILE_COPY);
		bool copied = CopyFileA(serverPath, localPath, FALSE) != 0;
		ProfEnd();
		if (!copied) {
			printf("Couldn't copy \"%s\" from server.\n", serverPath);
			return false;
		}
		if (!Server_TouchFile(localPath)) {
			return false;
		}
		Server_AddToFetchedTargetIdHash(position, targetId);
	}
	serverGlob.import->AddTargetFile(localPath);
	return true;
}

static bool Server_FetchCachedAssetId(const char *version) {
#line 601 FILE_PATH_SERVER
	assert(version);
	if (!Server_Query(
			QUERY_ALL,
			Server_FetchTargetFile,
			"SELECT targetFiles.name, targetFiles.id, targetFiles.crc, targetFiles.length FROM targetFileRefs, targetFiles WHERE targetFileRefs.assetId='%s' AND targetFileRefs.targetFileId=targetFiles.id;",
			version)) {
		printf("Warning! Couldn't download cached asset (id='%s')!\n", version);
		return false;
	}
	return Server_AddCachedAssetSourceFilesToImport(version);
}

class FstatClientUser : public ClientUser {
public:
	FstatClientUser() {
		isInPerforce = false;
		isInChangelist = false;
	}

	virtual void OutputStat(StrDict *varList);
	virtual void OutputError(char *errBuf);

	bool isInPerforce;
	bool isInChangelist;
	char version[48];
	char depotFile[1024];
};

void FstatClientUser::OutputStat(StrDict *varList) {
#line 638 FILE_PATH_SERVER
	assert(varList);
	isInChangelist = (varList->GetVar("change") != NULL);
	StrPtr *haveRev = varList->GetVar("haveRev");
	if (haveRev) {
		isInPerforce = true;
		strcpy(version, haveRev->Text());
	} else {
		isInPerforce = false;
	}
	StrPtr *depotFile = varList->GetVar("depotFile");
#line 657 FILE_PATH_SERVER
	assert(depotFile);
	strcpy(this->depotFile, depotFile->Text());
}

void FstatClientUser::OutputError(char *errBuf) {
	if (!strstr(errBuf, "- no such file(s).")) {
		fprintf(stderr, "P4 error: %s\n", errBuf);
	}
}

static void Server_EscapePerforceFilepath(const char *src, char *dst) {
	char c;
	do {
		c = *src;
		if (c == '@' || c == '#' || c == '%') {
			sprintf(dst, "%%%02x", c);
			dst += 3;
		} else {
			*dst = c;
			dst++;
		}
		src++;
	} while (c);
}

static bool GetLocalFileVersion(const char *path, char *outVersion) {
	Checksum128 crc;
	unsigned int length;
	if (!Server_GetFileCrcAndLength(path, NULL, &crc, &length)) {
		return false;
	}
	sprintf(outVersion, ":%s:%08x", Server_Checksum128ToString(&crc), length);
	return true;
}

static bool Server_GetFileWriteable(const char *filename, bool *outIsWriteable) {
#line 715 FILE_PATH_SERVER
	assert(filename);
#line 716 FILE_PATH_SERVER
	assert(outIsWriteable);
	DWORD attrs = GetFileAttributesA(filename);
	if (attrs == INVALID_FILE_ATTRIBUTES) {
		return false;
	}
	*outIsWriteable = (attrs & FILE_ATTRIBUTE_READONLY) == 0;
	return true;
}

static bool Server_GetSourceFileVersion_Core(const char *filename, char *replyString) {
	FstatClientUser user;
	char fullPath[MAX_PATH];
	char escapedPath[MAX_PATH * 3];
	char *argv[1];
#line 737 FILE_PATH_SERVER
	assert(filename);
#line 738 FILE_PATH_SERVER
	assert(replyString);
	sprintf(fullPath, "%s%s", serverGlob.baseDir, filename);
	Server_EscapePerforceFilepath(fullPath, escapedPath);
	argv[0] = escapedPath;
	ProfBegin(PROF_SERVER_PERFORCE);
	client.SetArgv(1, argv);
	user.isInPerforce = false;
	user.isInChangelist = false;
	client.Run("fstat", &user);
	ProfEnd();
	if (!user.isInPerforce) {
		return GetLocalFileVersion(fullPath, replyString);
	}
	if (memcmp(user.depotFile, g_cacheAcceptablePrefix.c_str(), g_cacheAcceptablePrefix.length()) != 0) {
		printf(
			"WARNING: Perforce file \"%s\" has depot name \"%s\" with incorrect prefix.\n-cacheprefix is currently set as \"%s\"\n",
			fullPath,
			user.depotFile,
			g_cacheAcceptablePrefix.c_str());
		return false;
	}
	if (user.isInChangelist) {
		return false;
	}
	bool isWriteable;
	if (!Server_GetFileWriteable(fullPath, &isWriteable)) {
		printf("WARNING: Perforce file \"%s\" could not be checked for attributes.\n", fullPath);
		return false;
	}
	if (isWriteable) {
		printf(
			"WARNING: Perforce file \"%s\" is locally writeable, yet not in a changelist.\n"
			"If you make the file non-writeable again without properly reverting,\n"
			"it may cause erroneous behavior.\n",
			fullPath);
		return false;
	}
	strcpy(replyString, user.version);
	return true;
}

static bool Server_GetSourceFileVersion(const char *filename, char *replyString) {
	std::map<std::string, std::string>::iterator it;
	it = p4VersionCache.find(filename);
	if (it != p4VersionCache.end()) {
		strcpy(replyString, it->second.c_str());
		return true;
	}
	if (!Server_GetSourceFileVersion_Core(filename, replyString)) {
		return false;
	}
	p4VersionCache[std::string(filename)] = std::string(replyString);
	return true;
}

static bool Server_CheckSourceFileVersion(MYSQL_ROW row) {
	char version[48];
#line 809 FILE_PATH_SERVER
	assert(row);
	if (!Server_GetSourceFileVersion(row[0], version)) {
		return false;
	}
	if (strcmp(version, row[1]) == 0) {
		return true;
	}
	return false;
}

static bool Server_CheckCachedAssetId(const char *version) {
#line 823 FILE_PATH_SERVER
	assert(version);
	return Server_Query(
		QUERY_ALL,
		Server_CheckSourceFileVersion,
		"SELECT sourceFiles.name, sourceFiles.version FROM sourceFiles, sourceFileRefs WHERE sourceFileRefs.assetId='%s' AND sourceFileRefs.sourceFileId=sourceFiles.id;",
		version);
}

static bool Server_TryCachedAssetId(MYSQL_ROW row) {
#line 830 FILE_PATH_SERVER
	assert(row);
	return Server_CheckCachedAssetId(row[0]) && Server_FetchCachedAssetId(row[0]);
}

static bool Server_GetSourceFileId(MYSQL_ROW row) {
#line 837 FILE_PATH_SERVER
	assert(row);
	strcpy(serverGlob.sourceFileId, row[0]);
	return true;
}

static bool Server_GetTargetFileId(MYSQL_ROW row) {
#line 845 FILE_PATH_SERVER
	assert(row);
	strcpy(serverGlob.targetFileId, row[0]);
	return true;
}

bool Server_SelectAsset(ConvertValue *import, int gdfVersion, int crcKey) {
#line 853 FILE_PATH_SERVER
	assert(import);
	if (!Server_Init()) {
		printf("Server Init Failed.\n");
		return false;
	}
#line 861 FILE_PATH_SERVER
	assert(!serverGlob.cachingAsset);
	serverGlob.import = import;
	serverGlob.gdfVersion = gdfVersion;
	Server_AssetChecksumGet(crcKey);
	strcpy(serverGlob.assetName, import->GetName());
	Server_StrCpyFixSlashes(serverGlob.baseDir, import->GetSourceRootDirectory());
	Server_StrCpyFixSlashes(serverGlob.gameDir, import->GetTargetRootDirectory());
	return true;
}

bool Server_FetchCachedAsset() {
#line 880 FILE_PATH_SERVER
	assert(serverInited);
#line 881 FILE_PATH_SERVER
	assert(!serverGlob.cachingAsset);
	return Server_Query(
		QUERY_ANY,
		Server_TryCachedAssetId,
		"SELECT id FROM assets WHERE name='%s' AND crc='%s' AND gameDir='%s' AND gdfVersion='%i' AND complete='1' ORDER BY id DESC;",
		serverGlob.assetName,
		Server_Checksum128ToString(&serverGlob.crc),
		serverGlob.gameDir,
		serverGlob.gdfVersion);
}

static void Server_AbortCachingAsset() {
#line 895 FILE_PATH_SERVER
	assert(serverGlob.cachingAsset);
	serverGlob.cachingAsset = false;
	printf("WARNING! Caching aborted for this asset.\n");
	mysql_query(&serverGlob.mysql, va("DELETE FROM assets WHERE id='%s';", serverGlob.assetId));
	mysql_query(&serverGlob.mysql, va("DELETE FROM sourceFiles WHERE assetId='%s';", serverGlob.assetId));
	mysql_query(&serverGlob.mysql, va("DELETE FROM targetFileRefs WHERE assetId='%s'", serverGlob.assetId));
	Server_QueryAffect("UNLOCK TABLES;");
}

bool Server_StartCachingAsset() {
#line 921 FILE_PATH_SERVER
	assert(serverInited);
#line 922 FILE_PATH_SERVER
	assert(!serverGlob.cachingAsset);
	serverGlob.cachingAsset = true;
	const char *crcStr = Server_Checksum128ToString(&serverGlob.crc);
	Server_QueryAffect("LOCK TABLES assets WRITE, sourceFiles WRITE, sourceFileRefs WRITE, targetFiles WRITE, targetFileRefs WRITE;");
	int inserted = Server_QueryAffect(
		"INSERT INTO assets (id, name, crc, gameDir, addedWhen, gdfVersion, complete) VALUES (DEFAULT, '%s', '%s', '%s', NOW(), '%i', '0');",
		serverGlob.assetName,
		crcStr,
		serverGlob.gameDir,
		serverGlob.gdfVersion);
	serverGlob.sourceFileRefsQuery = "INSERT INTO sourceFileRefs ( assetId, sourceFileId ) VALUES ";
	serverGlob.sourceFileRefCount = 0;
	serverGlob.targetFileRefsQuery = "INSERT INTO targetFileRefs ( assetId, targetFileId ) VALUES ";
	serverGlob.targetFileRefCount = 0;
	if (inserted == 1 && Server_GetLastInsertId(serverGlob.assetId)) {
		return true;
	}
	serverGlob.cachingAsset = false;
	Server_QueryAffect("UNLOCK TABLES;");
	return false;
}

bool Server_AddSourceToAsset(const char *filename) {
	SourceFileKey key;
	char cleanName[MAX_PATH];
	char version[48];
#line 956 FILE_PATH_SERVER
	assert(serverGlob.cachingAsset);
#line 957 FILE_PATH_SERVER
	assert(filename);
	Server_StrCpyFixSlashes(cleanName, filename);
	if (!Server_GetSourceFileVersion(cleanName, version)) {
		goto abort;
	}
	key = SourceFileKey(cleanName, version);
	{
		std::map<SourceFileKey, unsigned int>::iterator it;
		it = sourceFileIdCache.find(key);
		if (it != sourceFileIdCache.end()) {
			sprintf(serverGlob.sourceFileId, "%u", it->second);
		} else {
			if (!Server_Query(
					QUERY_ANY,
					Server_GetSourceFileId,
					"SELECT id FROM sourceFiles WHERE name='%s' AND version='%s'",
					cleanName,
					version)) {
				if (Server_QueryAffect(
						"INSERT INTO sourceFiles ( id, name, version ) VALUES ( DEFAULT, '%s', '%s' );",
						cleanName,
						version) != 1 ||
					!Server_GetLastInsertId(serverGlob.sourceFileId)) {
					goto abort;
				}
			}
			sourceFileIdCache[key] = atoi(serverGlob.sourceFileId);
		}
	}
	if (serverGlob.sourceFileRefCount) {
		serverGlob.sourceFileRefsQuery += ",";
	}
	serverGlob.sourceFileRefsQuery += va("('%s','%s')", serverGlob.assetId, serverGlob.sourceFileId);
	serverGlob.sourceFileRefCount++;
	return true;

abort:
	Server_AbortCachingAsset();
	return false;
}

bool Server_AddTargetToAsset(const char *filename) {
	TargetFileKey key;
	char cleanName[MAX_PATH];
	char localPath[MAX_PATH];
	char serverPath[MAX_PATH];
#line 1015 FILE_PATH_SERVER
	assert(serverInited);
#line 1016 FILE_PATH_SERVER
	assert(serverGlob.cachingAsset);
#line 1017 FILE_PATH_SERVER
	assert(filename);
	Server_StrCpyFixSlashes(cleanName, filename);
	sprintf(localPath, "%s%s", serverGlob.baseDir, cleanName);
	unsigned int crc;
	unsigned int length;
	if (!Server_GetFileCrcAndLength(localPath, &crc, NULL, &length)) {
		goto abort;
	}
	key = TargetFileKey(cleanName, std::pair<unsigned int, unsigned int>(crc, length));
	{
		std::map<TargetFileKey, unsigned int>::iterator it;
		it = targetFileIdCache.find(key);
		if (it != targetFileIdCache.end()) {
			sprintf(serverGlob.targetFileId, "%u", it->second);
		} else {
			if (!Server_Query(
					QUERY_ANY,
					Server_GetTargetFileId,
					"SELECT id FROM targetFiles WHERE name='%s' AND gameDir='%s' AND crc='%08x' AND length='%i'",
					cleanName,
					serverGlob.gameDir,
					crc,
					length)) {
				if (Server_QueryAffect(
						"INSERT INTO targetFiles (id, name, gameDir, crc, length ) VALUES (DEFAULT, '%s', '%s', '%08x', '%i' );",
						cleanName,
						serverGlob.gameDir,
						crc,
						length) != 1 ||
					!Server_GetLastInsertId(serverGlob.targetFileId)) {
					goto abort;
				}
				Server_BuildServerPathFromTargetFileId(serverPath, serverGlob.targetFileId);
				ProfBegin(PROF_SERVER_FILE_COPY);
				bool copied = CopyFileA(localPath, serverPath, FALSE) != 0;
				ProfEnd();
				if (!copied) {
					goto abort;
				}
			}
			targetFileIdCache[key] = atoi(serverGlob.targetFileId);
		}
	}
	if (serverGlob.targetFileRefCount) {
		serverGlob.targetFileRefsQuery += ",";
	}
	serverGlob.targetFileRefsQuery += va("('%s','%s')", serverGlob.assetId, serverGlob.targetFileId);
	serverGlob.targetFileRefCount++;
	return true;

abort:
	Server_AbortCachingAsset();
	return false;
}

bool Server_FinishCachingAsset() {
#line 1077 FILE_PATH_SERVER
	assert(serverInited);
#line 1078 FILE_PATH_SERVER
	assert(serverGlob.cachingAsset);
	if (serverGlob.sourceFileRefCount) {
		serverGlob.sourceFileRefsQuery += ";";
		if (Server_QueryAffect("%s", serverGlob.sourceFileRefsQuery.c_str()) != serverGlob.sourceFileRefCount) {
			Server_AbortCachingAsset();
			return false;
		}
	}
	if (serverGlob.targetFileRefCount) {
		serverGlob.targetFileRefsQuery += ";";
		if (Server_QueryAffect("%s", serverGlob.targetFileRefsQuery.c_str()) != serverGlob.targetFileRefCount) {
			Server_AbortCachingAsset();
			return false;
		}
	}
	if (Server_QueryAffect("UPDATE assets SET complete='1' WHERE id='%s';", serverGlob.assetId) != 1) {
		Server_AbortCachingAsset();
		return false;
	}
	Server_QueryAffect("UNLOCK TABLES;");
	serverGlob.cachingAsset = false;
	return true;
}
