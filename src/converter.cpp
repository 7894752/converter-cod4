#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <conio.h>
#include <direct.h>
#include <io.h>
#include <sys/stat.h>
#include <windows.h>
#include <tlhelp32.h>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <math.h>
#include <strstream>
#include <locale>
#include "assertive.h"
#include "convert_value.h"
#include "md4.h"
#include "q_import.h"
#include "server.h"
#include "Variable.h"
#include "Type.h"
#include "TypeData.h"
#include "TypeMap.h"
#include "ValueData.h"
#include "ValueMap.h"
#include "ValueStruct.h"
#include "utils.h"
#include "profile.h"

void GetErrorLineInfo(const char *sourceBuf, const char *pos, int *line, std::string *lineText, std::string *caretLine);
void ProcessAllGdtDirs(void (*callback)(const std::string &));

enum ConverterPlatform {
	CONVERTER_PLATFORM_NOT_SET = 0,
	CONVERTER_PLATFORM_PC = 1,
	CONVERTER_PLATFORM_XENON = 2,
	CONVERTER_PLATFORM_PS3 = 3
};

enum AssetDirType {
	ASSET_DIR_PLATFORM = 0,
	ASSET_DIR_SHARE = 1,
	ASSET_DIR_DEFAULT = 2,
	ASSET_DIR_CURRENT = 3,
	ASSET_DIR_COUNT = 4
};

enum AddCacheFileOp {
	ADD_CACHE_FILE_TARGET = 0,
	ADD_CACHE_FILE_UNCHANGED_TARGET = 1,
	ADD_CACHE_FILE_DEBUG = 2
};

enum ConvertReason {
	REASON_MISSING_FILE = 0,
	REASON_MISSING_CACHE_ENTRY = 1,
	REASON_ASSET_OUT_OF_DATE = 2,
	REASON_CLEAN_CONVERT = 3,
	REASON_NEW_VERSION = 4,
	REASON_ENTRY_CHANGED = 5,
	REASON_CACHE_DIRTY = 6,
	REASON_NEW_SOURCE_FILE = 7,
	REASON_CHANGED_SOURCE_FILE = 8,
	REASON_COUNT = 9
};

struct MemFreeEntry {
	MemFreeEntry *next;
	unsigned int size;
};

struct MemHistoryEntry {
	void *ptr;
	unsigned int size;
};

struct StringList {
	int num;
	int len;
	char *strings[1];
};

struct GdtBuffer {
	char *buf;
	int len;
};

struct TargetFileInfo_t {
	std::string file;
	std::string key;
	int size;
	unsigned int checksum;
	int version;
};

struct AssetZoneMap {
	const char *dir;
	const char *ext;
	const char *prefix;
	const char *suffix;
	int flags;
};

typedef int (*ConvertFunc)(ConvertValue *);

class ConvertInfo {
public:
	ConvertFunc Convert;
	std::string m_SourceDirectory;
	std::vector<std::string> m_TargetDirectory;
	std::vector<std::string> m_RelativeTargetDirectory;
	Variable *m_var;
	bool m_versionChanged;
	VariableList *m_cacheListPlatform;
	VariableList *m_cacheListDefault;
	std::string m_gdfName;
	int m_version;
	bool m_bUpdatedRefs;
	bool m_error;
	int m_dllIndex;
	std::string m_typeName;
	int m_convertIndex;
	int m_convertCount;

	void RemoveRefToTargetFiles(std::string entryName, std::map<std::string, StringList *> *cache, bool *saveFlag);
	void BuildTargetDirectoryList(DefFileEntry *deffile);
	bool UpToDate(bool skip);
	void UpdateRefToTargetFiles();
	bool ConvertAsset();
};

class ConvertValueImpl;

static const char *reasonNames[REASON_COUNT] = {
	"missing file",
	"missing cache entry",
	"asset out of date",
	"clean convert",
	"new version",
	"entry changed",
	"cache dirty",
	"new source file",
	"changed source file"
};

static const char *stageGdfList = "converter_gdf_files_0.txt";
static const char *converterXenonDeleteDirs = "converter_xenon_delete_dirs.txt";
static bool g_spam = true;

static unsigned char g_memoryBuf[0x20000000];
static int g_memoryPos;
static MemFreeEntry *g_freeEntryHead;
static MemHistoryEntry g_prevEntry[16];
static int g_prevEntryIndex;

static ConvertValueImpl *g_valueHead;
static char sys_processSemaphoreFile[32];
static struct {
	int reasonCount[REASON_COUNT];
} g_converter;

WORD g_defaultWinConsoleAttrib;
static bool g_processChangeList;
static int g_processedAllGdtFiles;
bool g_bPause;

static int g_bVerbose = 0;
static int g_bClean = 0;
static bool g_abort = false;
static bool g_saveSourceFilesCache = false;
static bool g_saveTargetFilesCache = false;
static bool g_saveDebugFilesCache = false;
static bool g_preprocess = false;
static bool g_neverAbort = false;
static bool g_alwaysAbort = false;
static bool g_serverCacheUse = false;
static bool g_serverCacheUpload = false;
static StringList *g_newSourceFiles = NULL;
static bool g_cacheEntry = false;
static int g_errorCount = 0;
HANDLE stdout_handle = NULL;

static unsigned int Com_BlockChecksum32(const void *buffer, unsigned int length) {
	return Com_BlockChecksumKey32(buffer, length, 0);
}

static std::string g_baseGameSrcCachePath[ASSET_DIR_COUNT];
static std::string g_baseChangeListCachePath;
static std::string g_baseGameTgtCachePath[ASSET_DIR_COUNT];
static std::string g_gamedir[ASSET_DIR_COUNT];
static std::map<std::string, std::set<std::string> *> g_singleConvertData;
static std::set<std::string> g_skipGdfNames;
static std::string g_sourceCacheName;
static std::string g_targetCacheName;
static std::string g_debugCacheName;
static std::set<std::string> g_rawChangeList;
static std::set<std::string> g_changeList;
static std::set<std::string> g_derivedChangeList;
static std::map<std::string, VariableList *> g_typeLists;
static std::map<std::string, VariableList *> g_cacheTypeListsPlatform;
static std::map<std::string, VariableList *> g_cacheTypeListsShare;
static std::map<std::string, VariableList *> g_changeListTypeLists;
static std::map<std::string, std::set<std::string> > g_referencedEntries;
static std::map<std::string, unsigned char> g_convertEntries;
static std::map<std::string, time_t> g_timeEntries;
static std::map<std::string, StringList *> g_sourceFilesCache;
static std::map<std::string, StringList *> g_targetFilesCache;
static std::map<std::string, StringList *> g_debugFilesCache;
static std::set<std::string> g_newTargetFiles;
static std::set<std::string> g_changedTargetFiles;
static std::set<std::string> g_newDebugFiles;
static std::vector<std::string> g_xenonDeleteDirs;
static std::map<std::string, GdtBuffer> g_convertFileNames;
static std::string g_zoneSoundaliasLoadspecs;

static void Finish();
static void DeleteTargetFileInfo(std::string reltrgfilename);
static void RemoveConvertFile(const std::string &filename);
static void AddConvertFile(const std::string &filename);
static void AddCacheFileToLists(const char *path, AddCacheFileOp op);
static bool FileExists(const std::string &filename);
static time_t GetFileTime(const std::string &filename);
static void CreateCanonicalFilename(char *dst, const char *src, int count);
static void AddCacheFile(StringList **list_p, const char *filename, bool checkDuplicate);
static std::string GetFilePath(const char *filename);
static bool IsWildcardFile(const char *filename);

class ConvertValueImpl : public ConvertValue {
public:
	Variable *m_var;
	VariableList *m_varList;
	std::string m_string;
	ConvertValueImpl *m_next;
	ConvertInfo *m_info;

	ConvertValueImpl();
	~ConvertValueImpl();

	void SetVariable(Variable *var);
	Variable *GetVariable(const char *key);

	virtual int GetVerbose();
	virtual const char *GetName();
	virtual const char *GetSourceDirectory();
	virtual const char *GetTargetDirectory(unsigned index);
	virtual const char *GetRelativeTargetDirectory(unsigned index);
	virtual const char *GetSourceRootDirectory();
	virtual const char *GetTargetRootDirectory();
	virtual const char *GetTargetPlatformRootDirectory();
	virtual const char *GetTargetSharedRootDirectory();
	virtual const char *GetNextKey(const char *key);
	virtual ConvertValue *GetValue(const char *key);
	virtual bool IsPrimType();
	virtual int GetPrimType();
	virtual Platform GetPlatform();
	virtual const char *GetPlatformName();
	virtual const char *GetString();
	virtual int GetInteger();
	virtual float GetFloat();
	virtual void AddTargetFile(const char *path);
	virtual void AddUnchangedTargetFile(const char *path);
	virtual void AddDebugFile(const char *path);
	virtual void AddSourceFile(const char *path);
	virtual void AddSourceAsset(const char *dir, const char *name, const char *extension);

	void Error(const char *msg);
	void RecordTargetFile(const std::string &relfilename, bool unchanged);
	void RecordTargetFiles();
};

int ConvertValueImpl::GetVerbose() {
	return g_bVerbose;
}

static int GetDirTypeForAsset(std::string name) {
	return (name.find(':') == std::string::npos) ? ASSET_DIR_DEFAULT : ASSET_DIR_PLATFORM;
}

static bool SetCurrentGameDirType(int type) {
	if (g_gamedir[ASSET_DIR_CURRENT] == g_gamedir[type]) {
		return false;
	}
	g_gamedir[ASSET_DIR_CURRENT] = g_gamedir[type];
	g_baseGameSrcCachePath[ASSET_DIR_CURRENT] = g_baseGameSrcCachePath[type];
	g_baseGameTgtCachePath[ASSET_DIR_CURRENT] = g_baseGameTgtCachePath[type];
	return true;
}

const char *ConvertValueImpl::GetName() {
	const char *colon = strchr(m_var->m_name.c_str(), ':');
	if (colon) {
		return colon + 1;
	}
	return m_var->m_name.c_str();
}

const char *ConvertValueImpl::GetSourceDirectory() {
	return m_info->m_SourceDirectory.c_str();
}

const char *ConvertValueImpl::GetTargetDirectory(unsigned index) {
#line 371
	assert(index < m_info->m_TargetDirectory.size());
	return m_info->m_TargetDirectory[index].c_str();
}

const char *ConvertValueImpl::GetRelativeTargetDirectory(unsigned index) {
#line 378
	assert(index < m_info->m_RelativeTargetDirectory.size());
	return m_info->m_RelativeTargetDirectory[index].c_str();
}

const char *ConvertValueImpl::GetSourceRootDirectory() {
	return g_baseDir.c_str();
}

const char *ConvertValueImpl::GetTargetRootDirectory() {
	return g_gamedir[ASSET_DIR_CURRENT].c_str();
}

const char *ConvertValueImpl::GetTargetPlatformRootDirectory() {
	return g_gamedir[ASSET_DIR_PLATFORM].c_str();
}

const char *ConvertValueImpl::GetTargetSharedRootDirectory() {
	return g_gamedir[ASSET_DIR_SHARE].c_str();
}

ConvertValueImpl::~ConvertValueImpl() {
	if (m_varList) {
		m_varList->ResetVariableWalk();
	}
}

void ConvertValueImpl::SetVariable(Variable *var) {
	m_var = var;
	Type *type = var->m_type;
#line 423
	assert(type);
	if (type->CastTypeData()) {
		m_varList = ((ValueData *)m_var->m_value)->m_list;
	} else if (type->CastTypeStruct()) {
		m_varList = &((ValueStruct *)m_var->m_value)->m_list;
	} else if (type->CastTypeMap()) {
		m_varList = &((ValueMap *)m_var->m_value)->m_list;
	} else {
		m_varList = 0;
	}
}

Variable *ConvertValueImpl::GetVariable(const char *key) {
	std::string keyStr;
	Type *type = m_var->m_type;
#line 452
	assert(type);
	if (!m_varList) {
		return 0;
	}
	if (!key) {
		return &m_varList->m_head;
	}
	keyStr = key;
	return m_varList->GetVariable(keyStr);
}

const char *ConvertValueImpl::GetNextKey(const char *key) {
	Variable *var = GetVariable(key);
	if (!var) {
		return 0;
	}
	var = var->m_next;
	if (var == &m_varList->m_head) {
		return 0;
	}
	return var->m_name.c_str();
}

ConvertValue *ConvertValueImpl::GetValue(const char *key) {
	Variable *var = GetVariable(key);
	if (!var) {
		return 0;
	}
	ConvertValueImpl *val = new ConvertValueImpl();
	val->m_next = g_valueHead;
	val->SetVariable(var);
	val->m_info = m_info;
	g_valueHead = val;
	return val;
}

ConvertValueImpl::ConvertValueImpl() {
}

bool ConvertValueImpl::IsPrimType() {
#line 498
	assert(m_var);
	Type *type = m_var->m_type;
#line 501
	assert(type);
	if (type->CastTypeData()) {
		return false;
	}
	if (type->CastTypeStruct()) {
		return false;
	}
	if (type->CastTypeMap()) {
		return false;
	}
	return true;
}

int ConvertValueImpl::GetPrimType() {
#line 519
	assert(m_var);
#line 521
	assert(IsPrimType());
	Type *type = m_var->m_type;
#line 524
	assert(type);
	if (type->CastTypeInteger()) {
		return 1;
	}
	if (type->CastTypeFloat()) {
		return 2;
	}
	return 0;
}

Platform ConvertValueImpl::GetPlatform() {
	return (Platform)g_platform;
}

const char *ConvertValueImpl::GetPlatformName() {
	return g_platformNames[g_platform].c_str();
}

const char *ConvertValueImpl::GetString() {
	if (!m_var) {
		return 0;
	}
#line 550
	assert(m_var->m_value);
	m_string = m_var->m_value->CastString();
	return m_string.c_str();
}

int ConvertValueImpl::GetInteger() {
	std::string s;
	if (!m_var) {
		return 0;
	}
#line 562
	assert(m_var->m_value);
	s = m_var->m_value->CastString();
	return atoi(s.c_str());
}

float ConvertValueImpl::GetFloat() {
	std::string s;
	if (!m_var) {
		return 0.0f;
	}
#line 574
	assert(m_var->m_value);
	s = m_var->m_value->CastString();
	return (float)atof(s.c_str());
}

std::map<std::string, bool> directories;

void CreatePath(std::string dir, std::string subdir) {
	ProfBegin(PROF_MKDIR);
	if (directories.find(dir) == directories.end()) {
		directories[dir] = true;
		_mkdir(dir.c_str());
	}
	int len = (int)subdir.length();
	for (int i = 0; i < len; i++) {
		char c = subdir[i];
		if (c == '\\' || c == '/') {
			if (directories.find(dir) == directories.end()) {
				directories[dir] = true;
				_mkdir(dir.c_str());
			}
			if (i == len - 1) {
				ProfEnd();
				return;
			}
		} else if (c == '.') {
			ProfEnd();
			return;
		}
		dir += c;
	}
	if (directories.find(dir) == directories.end()) {
		directories[dir] = true;
		_mkdir(dir.c_str());
	}
	ProfEnd();
}

static void CreateCanonicalFilename(char *dst, const char *src, int count) {
#line 637
	assert(count);
	char c;
	for (;;) {
		do {
			c = *src++;
		} while (c == '\\' || c == '/');
		while ((unsigned char)c >= ' ') {
			*dst++ = tolower(c);
			count--;
#line 652
			assert(count);
			if (c == '/') {
				break;
			}
			c = *src++;
			if (c == '\\') {
				c = '/';
			}
		}
		if (!c) {
			break;
		}
	}
	*dst = 0;
}

static void LogError() {
	g_errorCount++;
	if (g_preprocess) {
		Finish();
		exit(0);
	}
	if (g_neverAbort || g_abort) {
		return;
	}
	if (g_alwaysAbort) {
		printf("aborting....\n");
		fflush(stdout);
		g_abort = true;
		return;
	}
	printf("\nContinue? ( (y)es / (n)o / yes (a)ll )\n");
	fflush(stdout);
	for (;;) {
		ProfPause();
		char c = _getch();
		ProfResume();
		switch (c) {
		case 'y':
		case 'Y':
			printf("continuing...\n");
			fflush(stdout);
			return;
		case 'n':
		case 'N':
			printf("aborting...\n");
			fflush(stdout);
			g_abort = true;
			return;
		case 'a':
		case 'A':
			printf("continuing all...\n");
			fflush(stdout);
			g_neverAbort = true;
			return;
		}
	}
}

void Error(const char *msg) {
	if (g_cacheEntry) {
		return;
	}
	printf("\n************ ERROR ************\n");
	printf("%s", msg);
	fflush(stdout);
	LogError();
}

void ConvertValueImpl::Error(const char *msg) {
	printf("\n************ ERROR ************\n");
	printf("%s", msg);
	m_info->m_error = true;
}

static void AddCacheFile(StringList **files, const char *filename, bool checkDuplicates) {
	ProfBegin(PROF_CACHE_FILE);
	StringList *oldList = *files;
	StringList *list;
	int len;
	char *buf;
	if (!oldList) {
		len = (int)strlen(filename) + 1 + 8 + 4;
		list = (StringList *)malloc(len);
		list->num = 1;
		list->len = len;
		buf = (char *)&list->strings[1];
		strcpy(buf, filename);
		list->strings[0] = buf;
	} else {
		if (checkDuplicates) {
			for (int i = oldList->num - 1; i >= 0; i--) {
				if (!strcmp(oldList->strings[i], filename)) {
					ProfEnd();
					return;
				}
			}
		}
		len = (int)strlen(filename) + 1 + 4 + oldList->len;
		list = (StringList *)malloc(len);
		list->num = oldList->num + 1;
		list->len = len;
		int oldTotalStrLen = oldList->len - (oldList->num * 4 + 8);
		memcpy(&list->strings[list->num], &oldList->strings[oldList->num], oldTotalStrLen);
		buf = (char *)&list->strings[list->num] + oldTotalStrLen;
		int offset = (int)((char *)list - (char *)oldList) + 4;
		for (int i = oldList->num - 1; i >= 0; i--) {
			list->strings[i] = oldList->strings[i] + offset;
		}
		strcpy(buf, filename);
		list->strings[list->num - 1] = buf;
		free(oldList);
	}
	*files = list;
	ProfEnd();
}

static void AddCacheFileList(StringList **list_p, std::set<std::string> *files) {
	ProfBegin(PROF_CACHE_FILE);
	int extraLen = 0;
	int extraNum = 0;
	for (std::set<std::string>::iterator iter = files->begin(); iter != files->end(); iter++) {
		extraLen += (int)iter->length() + 5;
		extraNum++;
	}
	if (!extraNum) {
		ProfEnd();
		return;
	}
	StringList *oldList = *list_p;
	if (oldList) {
		extraLen += oldList->len;
		extraNum += oldList->num;
	} else {
		extraLen += 8;
	}
	StringList *newList = (StringList *)malloc(extraLen);
	newList->num = extraNum;
	newList->len = extraLen;
	int idx;
	int strOff;
	if (oldList) {
		int headerOld = oldList->num * 4 + 8;
		int strBytes = oldList->len - headerOld;
		memcpy(&newList->strings[extraNum], &oldList->strings[oldList->num], strBytes);
		int delta = (extraNum - oldList->num) * 4 + ((char *)newList - (char *)oldList);
		for (idx = 0; idx < oldList->num; idx++) {
			newList->strings[idx] = oldList->strings[idx] + delta;
		}
		strOff = oldList->len + (extraNum - oldList->num) * 4;
		free(oldList);
	} else {
		idx = 0;
		strOff = extraNum * 4 + 8;
	}
	for (std::set<std::string>::iterator iter = files->begin(); iter != files->end(); iter++, idx++) {
		char *dst = (char *)newList + strOff;
		newList->strings[idx] = dst;
		int slen = (int)iter->length() + 1;
		memcpy(dst, iter->c_str(), slen);
		strOff += slen;
	}
	*list_p = newList;
	ProfEnd();
}

static void ClearCacheFiles(std::map<std::string, StringList *> &cache) {
	for (std::map<std::string, StringList *>::iterator iter = cache.begin(); iter != cache.end(); iter++) {
		if (iter->second) {
			free(iter->second);
		}
	}
	cache.clear();
}

static void RemoveSourceCacheFile(std::string entryName) {
	std::map<std::string, StringList *>::iterator iter = g_sourceFilesCache.find(entryName);
	if (iter == g_sourceFilesCache.end()) {
		return;
	}
	if (iter->second) {
		free(iter->second);
	}
	g_saveSourceFilesCache = true;
	g_sourceFilesCache.erase(entryName);
}

static void ClearSourceCacheFile(const std::string &entryName) {
	std::map<std::string, StringList *>::iterator iter = g_sourceFilesCache.find(entryName);
	if (iter == g_sourceFilesCache.end()) {
		return;
	}
	StringList *list = iter->second;
	if (list && list->num) {
		char c = list->strings[0][0];
		if (c == '?') {
			return;
		}
		if (c == ':') {
			g_saveSourceFilesCache = true;
			list->strings[0][0] = '?';
			return;
		}
	}
	RemoveSourceCacheFile(entryName);
}

static void LoadCacheFiles(std::map<std::string, StringList *> &cache, const std::string &filename) {
	std::string entryName;
	std::string relfilename;
	ProfBegin(PROF_FILE_OPEN);
	FILE *f = fopen(filename.c_str(), "rb");
	ProfEnd();
	if (!f) {
		return;
	}
	ProfBegin(PROF_FILE_SEEK);
	fseek(f, 0, SEEK_END);
	int size = ftell(f);
	if (size <= 0) {
		ProfEnd();
		ProfBegin(PROF_FILE_OPEN);
		fclose(f);
		ProfEnd();
		return;
	}
	fseek(f, 0, SEEK_SET);
	ProfEnd();

	char *buf = (char *)malloc(size + 1);
	const char *p = buf;
	ProfBegin(PROF_FILE_READ);
	if ((int)fread(buf, 1, size, f) != size) {
		ProfEnd();
		free(buf);
		Error(va("Short read in LoadCacheFiles\n"));
		ProfBegin(PROF_FILE_OPEN);
		fclose(f);
		ProfEnd();
		return;
	}
	ProfEnd();
	ProfBegin(PROF_FILE_OPEN);
	fclose(f);
	ProfEnd();

	buf[size] = 0;
	for (;;) {
		const char *token = COM_ParseExt(&p, 1);
		if (!p) {
			break;
		}
		entryName = token;
		int num = atoi(COM_ParseExt(&p, 1));
		if (!num) {
			cache[entryName] = 0;
		} else {
			int len = atoi(COM_ParseExt(&p, 1));
			StringList *list = (StringList *)malloc(len);
			list->num = num;
			char *dst = (char *)&list->strings[num];
			for (int i = 0; i < num; i++) {
				strcpy(dst, COM_ParseExt(&p, 1));
				list->strings[i] = dst;
				dst += strlen(dst) + 1;
			}
			list->len = (int)(dst - (char *)list);
#line 1038
			assertx(list->len <= len, va("Bad cache file %s", filename.c_str()));
			cache[entryName] = list;
		}
	}
	free(buf);
}

static void SaveCacheFiles(std::map<std::string, StringList *> &cache, std::string filename) {
	std::string formatted;
	ProfBegin(PROF_FILE_OPEN);
	FILE *f = fopen(filename.c_str(), "wb");
	ProfEnd();
	if (!f) {
		return;
	}
	for (std::map<std::string, StringList *>::iterator iter = cache.begin(); iter != cache.end(); iter++) {
		StringList *list = iter->second;
		if (!list) {
			ProfBegin(PROF_FILE_WRITE);
			fprintf(f, "\"%s\" 0\n", iter->first.c_str());
			ProfEnd();
		} else {
#line 1071
			assert(list->num);
			formatted = ConvertToFileFormat(iter->first);
			ProfBegin(PROF_FILE_WRITE);
			fprintf(f, "\"%s\" %d %d", formatted.c_str(), list->num, list->len);
			ProfEnd();
			for (int i = 0; i < list->num; i++) {
				formatted = ConvertToFileFormat(list->strings[i]);
				ProfBegin(PROF_FILE_WRITE);
				fprintf(f, " \"%s\"", formatted.c_str());
				ProfEnd();
			}
			ProfBegin(PROF_FILE_WRITE);
			fprintf(f, "\n");
			ProfEnd();
		}
	}
	ProfBegin(PROF_FILE_OPEN);
	fclose(f);
	ProfEnd();
}

static std::string GetFilePath(const char *filename) {
	char path[2048];
	int i = (int)strlen(filename) - 1;
	while (i >= 0 && filename[i] != '\\' && filename[i] != '/') {
		i--;
	}
	i++;
	memcpy(path, filename, i);
	path[i] = 0;
	return path;
}

static bool IsWildcardFile(const char *filename) {
	return filename[strlen(filename) - 1] == '*';
}

static bool IsConvertFile(const std::string &filename) {
	int len = (int)filename.length();
	if (len <= 4) {
		return false;
	}
	return stricmp(filename.c_str() + len - 4, ".gdt") == 0;
}

static void LoadXenonDeleteDirs() {
#line 1139
	assert(g_platform == CONVERTER_PLATFORM_XENON);
	FILE *f = fopen(converterXenonDeleteDirs, "rb");
	if (!f) {
		return;
	}
	char buf[1024];
	while (NextFileInList(f, buf, sizeof(buf))) {
		g_xenonDeleteDirs.push_back(buf);
	}
	fclose(f);
}

static bool ShouldDeleteFileOnXenon(const char *relfilename) {
#line 1158
	assert(g_platform == CONVERTER_PLATFORM_XENON);
	std::vector<std::string>::iterator iter;
	for (iter = g_xenonDeleteDirs.begin(); iter != g_xenonDeleteDirs.end(); ++iter) {
		int len = (int)(*iter).length();
		if (!strnicmp(relfilename, (*iter).c_str(), len)) {
			char c = relfilename[len];
			if (c == '/' || c == '\\') {
				return true;
			}
		}
	}
	return false;
}

static void DeleteFileTargetFile(const std::string &relfilename) {
	std::string fullPath;
	if (IsConvertFile(relfilename)) {
		RemoveConvertFile(relfilename);
	}
	fullPath = g_baseDir + relfilename;
	DeleteFileA(fullPath.c_str());
#line 1186
	assert(g_platform != CONVERTER_PLATFORM_NOT_SET);
	if (g_platform != CONVERTER_PLATFORM_XENON) {
		return;
	}
	const char *s = relfilename.c_str();
	if (strnicmp(s, "xenon", 5) || (s[5] != '/' && s[5] != '\\')) {
		return;
	}
	char xenonPath[1024];
	s += 6;
	char *dst = xenonPath;
	for (;;) {
		char c = *s;
		if (c == '/') {
			c = '\\';
		}
		*dst = c;
		if (!c) {
			break;
		}
		s++;
		dst++;
	}
	if (ShouldDeleteFileOnXenon(xenonPath)) {
		ShellExecuteA(NULL, "open", "xenon_deletefile.bat", xenonPath, NULL, SW_HIDE);
	}
}

static void DeleteFileWildcard(const char *relfilename) {
	std::string reltrgfilename;
	std::string dir;
	std::string file;
	std::string fullPath;

	fullPath = g_baseDir + relfilename;
	if (IsWildcardFile(relfilename)) {
		WIN32_FIND_DATAA findData;
		ProfBegin(PROF_FILE_WILDCARD);
		HANDLE hFind = FindFirstFileA(fullPath.c_str(), &findData);
		ProfEnd();
		if (hFind != INVALID_HANDLE_VALUE) {
			dir = GetFilePath(relfilename);
			for (;;) {
				file = dir + findData.cFileName;
				std::map<std::string, std::set<std::string> >::iterator iter = g_referencedEntries.find(file);
				if (iter != g_referencedEntries.end()) {
#line 1244
					assert(iter->second.size());
				} else {
					ProfBegin(PROF_FILE_DELETE);
					DeleteFileTargetFile(file);
					ProfEnd();
				}
				ProfBegin(PROF_FILE_WILDCARD);
				BOOL more = FindNextFileA(hFind, &findData);
				ProfEnd();
				if (!more) {
					break;
				}
			}
			FindClose(hFind);
		}
	} else {
#line 1265
		assert(g_referencedEntries.find(relfilename) == g_referencedEntries.end());
		ProfBegin(PROF_FILE_DELETE);
		DeleteFileTargetFile(relfilename);
		ProfEnd();
	}
}

static void AddCacheFileToLists(const char *path, AddCacheFileOp op) {
	std::string relfilename;
	ProfBegin(PROF_REL_FILENAME);
	relfilename = MakeRelativePath(g_baseDir, path);
	ProfEnd();
	if (relfilename.empty()) {
		Error(va("file '%s' is not under '%s'\n", path, g_baseDir.c_str()));
		return;
	}
	if (op == ADD_CACHE_FILE_TARGET || op == ADD_CACHE_FILE_UNCHANGED_TARGET) {
		CreatePath(g_baseGameTgtCachePath[ASSET_DIR_DEFAULT], relfilename + ".");
	}
	CreatePath(g_baseDir, relfilename + ".");
	char canonical[2048];
	CreateCanonicalFilename(canonical, relfilename.c_str(), sizeof(canonical));
	if (op == ADD_CACHE_FILE_TARGET || op == ADD_CACHE_FILE_UNCHANGED_TARGET) {
		g_newTargetFiles.insert(canonical);
	}
	if (op == ADD_CACHE_FILE_TARGET) {
		g_changedTargetFiles.insert(canonical);
	}
	if (op == ADD_CACHE_FILE_DEBUG) {
		g_newDebugFiles.insert(canonical);
	}
}

void ConvertValueImpl::AddTargetFile(const char *path) {
	AddCacheFileToLists(path, ADD_CACHE_FILE_TARGET);
}

void ConvertValueImpl::AddUnchangedTargetFile(const char *path) {
	AddCacheFileToLists(path, ADD_CACHE_FILE_UNCHANGED_TARGET);
}

void ConvertValueImpl::AddDebugFile(const char *path) {
	AddCacheFileToLists(path, ADD_CACHE_FILE_DEBUG);
}

static bool FileExists(const std::string &filename) {
	return _access(filename.c_str(), 0) == 0;
}

static time_t GetFileTime(const std::string &filename) {
	std::map<std::string, time_t>::iterator iter;
	iter = g_timeEntries.find(filename.c_str());
	if (iter != g_timeEntries.end()) {
		return iter->second;
	}
	struct _stat st;
	ProfBegin(PROF_FILE_TIME);
	time_t t = (_stat(filename.c_str(), &st) == 0) ? st.st_mtime : 0;
	ProfEnd();
	g_timeEntries[filename] = t;
	return t;
}

void ConvertValueImpl::AddSourceFile(const char *path) {
	std::string dir;
	std::string file;
	std::string relfilename;
	struct _stat st;
	WIN32_FIND_DATAA findData;

	ProfBegin(PROF_REL_FILENAME);
	relfilename = MakeRelativePath(g_baseDir, path);
	ProfEnd();
	if (relfilename.empty()) {
		Error(va("file '%s' is not under '%s'\n", path, g_baseDir.c_str()));
		return;
	}
	char canonical[2048];
	CreateCanonicalFilename(canonical, relfilename.c_str(), sizeof(canonical));
	AddCacheFile(&g_newSourceFiles, canonical, true);
	if (IsWildcardFile(relfilename.c_str())) {
		ProfBegin(PROF_FILE_WILDCARD);
		HANDLE hFind = FindFirstFileA(path, &findData);
		ProfEnd();
		if (hFind != INVALID_HANDLE_VALUE) {
			dir = GetFilePath(relfilename.c_str());
			for (;;) {
				file = dir + findData.cFileName;
				CreateCanonicalFilename(canonical, file.c_str(), sizeof(canonical));
				AddCacheFile(&g_newSourceFiles, canonical, true);
				ProfBegin(PROF_FILE_WILDCARD);
				if (!FindNextFileA(hFind, &findData)) {
					FindClose(hFind);
					ProfEnd();
					break;
				}
				ProfEnd();
			}
			return;
		}
	} else if (!_stat(path, &st)) {
		return;
	}
	Error(va("Could not find source file '%s'\n", path));
}

void ConvertValueImpl::AddSourceAsset(const char *dir, const char *name, const char *extension) {
	std::string paths[2];
#line 1420
	assert(dir);
	assert(name);
	assert(extension);
	paths[0] = g_baseDir + g_gamedir[ASSET_DIR_SHARE] + dir + name + extension;
	paths[1] = g_baseDir + g_gamedir[ASSET_DIR_PLATFORM] + dir + name + extension;
	bool exists[2];
	exists[0] = FileExists(paths[0]);
	exists[1] = FileExists(paths[1]);
	if (exists[0] || !exists[1]) {
		AddSourceFile(paths[0].c_str());
	}
	if (exists[1] || !exists[0]) {
		AddSourceFile(paths[1].c_str());
	}
}

static void AddRefToTargetFilesInternal(StringList *list, std::string entryName) {
	std::string reltrgfilename;
	std::string cachefilename;
	if (!list) {
		return;
	}
#line 1446
	assert(list->num);
	for (int i = list->num - 1; i >= 0; i--) {
		const char *file = list->strings[i];
		if (*file) {
			g_referencedEntries[file].insert(entryName);
		}
	}
}

static void FilterTargetFiles(const std::string &entryName, std::map<std::string, StringList *> *cache, std::set<std::string> *newFiles, bool *saveFlag) {
	std::string reltrgfilename;
	std::map<std::string, StringList *>::iterator iter;
	iter = cache->find(entryName);
	if (iter == cache->end()) {
		return;
	}
	StringList *list = iter->second;
	if (!list) {
		return;
	}
#line 1476
	assert(list->num);
	for (int i = 0; i < list->num; i++) {
		const char *file = list->strings[i];
		if (*file) {
			if (newFiles->find(file) == newFiles->end()) {
				continue;
			}
			*saveFlag = true;
			list->strings[i] = "";
		}
	}
}

void ConvertInfo::RemoveRefToTargetFiles(std::string entryName, std::map<std::string, StringList *> *cache, bool *saveFlag) {
	std::string reltrgfilename;
	std::map<std::string, StringList *>::iterator iter = cache->find(entryName);
	if (iter == cache->end()) {
		return;
	}
	StringList *list = iter->second;
	*saveFlag = true;
	cache->erase(entryName);
	if (!list) {
		return;
	}
#line 1513
	assert(list->num);
	for (int i = 0; i < list->num; i++) {
		const char *file = list->strings[i];
		if (*file) {
			UpdateRefToTargetFiles();
			std::map<std::string, std::set<std::string> >::iterator refIter;
			refIter = g_referencedEntries.find(file);
			if (refIter != g_referencedEntries.end()) {
				refIter->second.erase(entryName);
				if (refIter->second.size()) {
					continue;
				}
				g_referencedEntries.erase(file);
			}
			DeleteFileWildcard(file);
			DeleteTargetFileInfo(file);
		}
	}
	free(list);
}

void ConvertInfo::BuildTargetDirectoryList(DefFileEntry *deffile) {
	m_TargetDirectory.clear();
	for (unsigned int i = 0; i < deffile->targetDirs.size(); i++) {
		m_TargetDirectory.push_back(g_baseDir + g_gamedir[ASSET_DIR_CURRENT] + deffile->targetDirs[i].dir);
	}
}

static void SetTargetFiles(std::string entryName, bool *saveFlag, std::map<std::string, StringList *> *cache, std::set<std::string> *newFiles, bool keepEmpty) {
	*saveFlag = true;
	(*cache)[entryName] = 0;
	std::map<std::string, StringList *>::iterator iter;
	iter = cache->find(entryName);
	StringList **list_p = &iter->second;
	ProfBegin(PROF_REF_COUNT);
	AddCacheFileList(list_p, newFiles);
	AddRefToTargetFilesInternal(*list_p, entryName);
	ProfEnd();
	if (!keepEmpty && !*list_p) {
		cache->erase(entryName);
	}
}

static bool ReadTargetFileInfo(std::string reltrgfilename, TargetFileInfo_t *info) {
	std::string cacheFilename;
	if (IsWildcardFile(reltrgfilename.c_str())) {
		reltrgfilename = reltrgfilename.substr(0, reltrgfilename.length() - 1);
#line 1595
		assert(!IsWildcardFile( reltrgfilename.c_str() ));
	}
	cacheFilename = g_baseGameTgtCachePath[ASSET_DIR_CURRENT] + reltrgfilename;
	ProfBegin(PROF_FILE_OPEN);
	FILE *f = fopen(cacheFilename.c_str(), "rb");
	ProfEnd();
	if (!f) {
		return false;
	}
	const int BUFFER_LEN = 2048;
	char fileBuf[BUFFER_LEN];
	char keyBuf[BUFFER_LEN];
	info->size = 0;
	info->checksum = 0;
	info->version = 0;
	fileBuf[0] = 0;
	keyBuf[0] = 0;
	ProfBegin(PROF_FILE_READ);
	int count = fscanf(f, "%s%s%d%u%d", fileBuf, keyBuf, &info->size, &info->checksum, &info->version);
	ProfEnd();
	if (count != 5) {
		return false;
	}
	ProfBegin(PROF_FILE_OPEN);
	fclose(f);
	ProfEnd();
#line 1623
	assert(strlen(fileBuf) < BUFFER_LEN);
	assert(strlen(keyBuf) < BUFFER_LEN);
	info->file = fileBuf;
	info->key = keyBuf;
	return true;
}

static void WriteTargetFileInfo(std::string reltrgfilename, const TargetFileInfo_t *info) {
	std::string cacheFilename;
	if (IsWildcardFile(reltrgfilename.c_str())) {
		reltrgfilename = reltrgfilename.substr(0, reltrgfilename.length() - 1);
#line 1639
		assert(!IsWildcardFile( reltrgfilename.c_str() ));
	}
	cacheFilename = g_baseGameTgtCachePath[ASSET_DIR_CURRENT] + reltrgfilename;
	ProfBegin(PROF_FILE_OPEN);
	FILE *f = fopen(cacheFilename.c_str(), "wb");
	ProfEnd();
	if (!f) {
		return;
	}
	ProfBegin(PROF_FILE_WRITE);
	fprintf(f, "%s\n%s\n%d\n%u\n%d\n", info->file.c_str(), info->key.c_str(), info->size, info->checksum, info->version);
	ProfEnd();
	ProfBegin(PROF_FILE_OPEN);
	fclose(f);
	ProfEnd();
}

static void DeleteTargetFileInfo(std::string reltrgfilename) {
	std::string cacheFilename;
	if (IsWildcardFile(reltrgfilename.c_str())) {
		reltrgfilename = reltrgfilename.substr(0, reltrgfilename.length() - 1);
#line 1666
		assert(!IsWildcardFile( reltrgfilename.c_str() ));
	}
	cacheFilename = g_baseGameTgtCachePath[ASSET_DIR_DEFAULT] + reltrgfilename;
	ProfBegin(PROF_FILE_DELETE);
	DeleteFileA(cacheFilename.c_str());
	ProfEnd();
	if (g_baseGameTgtCachePath[ASSET_DIR_DEFAULT] != g_baseGameTgtCachePath[ASSET_DIR_PLATFORM]) {
		cacheFilename = g_baseGameTgtCachePath[ASSET_DIR_PLATFORM] + reltrgfilename;
		ProfBegin(PROF_FILE_DELETE);
		DeleteFileA(cacheFilename.c_str());
		ProfEnd();
	}
}

static int ReadDeffileVersion(const std::string &filename) {
	ProfBegin(PROF_FILE_OPEN);
	FILE *f = fopen(filename.c_str(), "rb");
	ProfEnd();
	if (!f) {
		return 0;
	}
	int version = 0;
	ProfBegin(PROF_FILE_READ);
	fscanf(f, "%d", &version);
	ProfEnd();
	ProfBegin(PROF_FILE_OPEN);
	fclose(f);
	ProfEnd();
	return version;
}

static void WriteDeffileVersion(const std::string &filename, int version) {
	ProfBegin(PROF_FILE_OPEN);
	FILE *f = fopen(filename.c_str(), "wb");
	ProfEnd();
	if (!f) {
		return;
	}
	ProfBegin(PROF_FILE_WRITE);
	fprintf(f, "%d", version);
	ProfEnd();
	ProfBegin(PROF_FILE_OPEN);
	fclose(f);
	ProfEnd();
}

static void PreConvert() {
	g_valueHead = 0;
}

static void PostConvert() {
	while (g_valueHead) {
		ConvertValueImpl *next = g_valueHead->m_next;
		delete g_valueHead;
		g_valueHead = next;
	}
}

static void HandleGdtTargetFile(const std::string &relfilename, bool fileError) {
	if (IsConvertFile(relfilename)) {
		RemoveConvertFile(relfilename);
		if (!fileError) {
			AddConvertFile(relfilename);
		}
	}
}

void ConvertValueImpl::RecordTargetFile(const std::string &relfilename, bool unchanged) {
	std::string fullPath;
	std::string dir;
	std::string file;
	TargetFileInfo_t info;
	std::set<std::string> refEntries;
	std::string refEntryName;

	unsigned int totalChecksum;
	bool fileError = false;
	bool hadError = m_info->m_error;
	int totalSize;

	fullPath = g_baseDir + relfilename;
	if (IsWildcardFile(relfilename.c_str())) {
		WIN32_FIND_DATAA findData;
		ProfBegin(PROF_FILE_WILDCARD);
		HANDLE hFind = FindFirstFileA(fullPath.c_str(), &findData);
		ProfEnd();
		if (hFind == INVALID_HANDLE_VALUE) {
			if (!m_info->m_error) {
				Error(va("file '%s' was not generated\n", fullPath.c_str()));
			}
			return;
		}
		dir = GetFilePath(fullPath.c_str());
		totalSize = 0;
		totalChecksum = 0;
		for (;;) {
			file = dir + findData.cFileName;
			ProfBegin(PROF_FILE_OPEN);
			FILE *f = fopen(file.c_str(), "rb");
			ProfEnd();
			if (!f) {
				if (!hadError) {
					Error(va("file '%s' was not generated\n", file.c_str()));
				}
				fileError = true;
				break;
			}
			ProfBegin(PROF_FILE_SEEK);
			fseek(f, 0, SEEK_END);
			int size = ftell(f);
			fseek(f, 0, SEEK_SET);
			ProfEnd();
			if (!size) {
				ProfBegin(PROF_FILE_OPEN);
				fclose(f);
				ProfEnd();
				if (!hadError) {
					Error(va("file '%s' was generated, but is 0 size (deleting).\n", file.c_str()));
				}
				DeleteFileA(file.c_str());
				fileError = true;
				break;
			}
			void *buf = malloc(size);
			ProfBegin(PROF_FILE_READ);
			fread(buf, 1, size, f);
			ProfEnd();
			ProfBegin(PROF_FILE_OPEN);
			fclose(f);
			ProfEnd();
			totalChecksum += Com_BlockChecksum32(buf, size);
			free(buf);
			totalSize += size;
			ProfBegin(PROF_FILE_WILDCARD);
			bool more = (FindNextFileA(hFind, &findData) == TRUE);
			ProfEnd();
			if (!more) {
				break;
			}
		}
		ProfBegin(PROF_FILE_WILDCARD);
		FindClose(hFind);
		ProfEnd();
	} else if (unchanged && ReadTargetFileInfo(relfilename, &info)) {
		totalSize = info.size;
		totalChecksum = info.checksum;
	} else {
		ProfBegin(PROF_FILE_OPEN);
		FILE *f = fopen(fullPath.c_str(), "rb");
		ProfEnd();
		if (!f) {
			if (!hadError) {
				Error(va("file '%s' was not generated\n", fullPath.c_str()));
			}
			fileError = true;
			totalSize = 0;
			totalChecksum = 0;
		} else {
			ProfBegin(PROF_FILE_SEEK);
			fseek(f, 0, SEEK_END);
			totalSize = ftell(f);
			fseek(f, 0, SEEK_SET);
			ProfEnd();
			if (!totalSize) {
				ProfBegin(PROF_FILE_OPEN);
				fclose(f);
				ProfEnd();
				if (!hadError) {
					Error(va("file '%s' was generated, but is 0 size (deleting).\n", fullPath.c_str()));
				}
				DeleteFileA(fullPath.c_str());
				fileError = true;
				totalChecksum = 0;
			} else {
				void *buf = malloc(totalSize);
				ProfBegin(PROF_FILE_READ);
				fread(buf, 1, totalSize, f);
				ProfEnd();
				ProfBegin(PROF_FILE_OPEN);
				fclose(f);
				ProfEnd();
				totalChecksum = Com_BlockChecksum32(buf, totalSize);
				free(buf);
			}
		}
	}

	HandleGdtTargetFile(relfilename, fileError);

	if (!fileError) {
		if (ReadTargetFileInfo(relfilename, &info) &&
			info.size == totalSize &&
			info.checksum == totalChecksum &&
			info.version == m_info->m_version) {
			return;
		}
		info.file = m_info->m_gdfName;
		info.key = GetName();
		info.size = totalSize;
		info.checksum = totalChecksum;
		info.version = m_info->m_version;
		WriteTargetFileInfo(relfilename, &info);
	} else {
		DeleteTargetFileInfo(relfilename);
	}

	m_info->UpdateRefToTargetFiles();
	std::map<std::string, std::set<std::string> >::iterator refIter;
	refIter = g_referencedEntries.find(relfilename);
	if (refIter == g_referencedEntries.end()) {
		return;
	}
	refEntries = refIter->second;
	bool conflict = false;
	std::set<std::string>::iterator iter2;
	for (iter2 = refEntries.begin(); iter2 != refEntries.end(); ++iter2) {
		refEntryName = *iter2;
		std::map<std::string, unsigned char>::iterator ceIter;
		ceIter = g_convertEntries.find(refEntryName);
		if (ceIter == g_convertEntries.end()) {
			// not a known convert entry: nothing to update, it still counts as a conflict
		} else {
			unsigned char state = ceIter->second;
			if (state != 0) {
				continue;
			}
			ceIter->second = 2;
		}
		conflict = true;
		m_info->RemoveRefToTargetFiles(refEntryName, &g_targetFilesCache, &g_saveTargetFilesCache);
		ClearSourceCacheFile(refEntryName);
		Error(va("file '%s' has a conflict between entry '%s' and '%s' of '%s'\n",
			fullPath.c_str(), GetName(), refEntryName.c_str(), m_info->m_gdfName.c_str()));
	}
	if (!conflict) {
		return;
	}
	for (iter2 = refEntries.begin(); iter2 != refEntries.end(); ++iter2) {
		refEntryName = *iter2;
		std::map<std::string, unsigned char>::iterator ceIter;
		ceIter = g_convertEntries.find(refEntryName);
		if (ceIter != g_convertEntries.end() && ceIter->second == 1) {
			ceIter->second = 2;
			m_info->RemoveRefToTargetFiles(refEntryName, &g_targetFilesCache, &g_saveTargetFilesCache);
			ClearSourceCacheFile(refEntryName);
		}
	}
}

void ConvertValueImpl::RecordTargetFiles() {
	for (std::set<std::string>::iterator iter = g_newTargetFiles.begin(); iter != g_newTargetFiles.end(); ++iter) {
		bool unchanged = (g_changedTargetFiles.find(*iter) == g_changedTargetFiles.end());
		RecordTargetFile(*iter, unchanged);
	}
}

bool ConvertInfo::UpToDate(bool skip) {
	std::string relfilename;
	std::string fullPath;
	std::string dir;
	TargetFileInfo_t info;
	std::string entryName;
	std::string file;
	std::string newestSourceFile;
	std::string oldestTargetFile;
	char **sourceFiles;
	int numSourceFiles;
	int i;
	time_t time;
	HANDLE h;
	int success;
	WIN32_FIND_DATAA wfd;
	stringBuffer buf1, buf2;
	char str2[20000];
	char str1[20000];

	entryName = m_var->m_name;
	if (g_bClean) {
		if (!skip) {
			if (g_spam) {
				printf("\nwill convert '%s':\nclean convert\n", entryName.c_str());
			} else {
				g_converter.reasonCount[REASON_CLEAN_CONVERT]++;
			}
		}
		return false;
	}

	std::map<std::string, StringList *>::iterator srcIter;
	srcIter = g_sourceFilesCache.find(entryName);
	if (srcIter == g_sourceFilesCache.end()) {
		if (!skip) {
			if (g_spam) {
				printf("\nwill convert '%s':\nno source cache entry\n", entryName.c_str());
			} else {
				g_converter.reasonCount[REASON_MISSING_CACHE_ENTRY]++;
			}
		}
		return false;
	}

	if (srcIter->second && srcIter->second->num && srcIter->second->strings[0][0] == '?') {
		if (!skip) {
			if (g_spam) {
				printf("\nwill convert '%s':\nout of date\n", entryName.c_str());
			} else {
				g_converter.reasonCount[REASON_ASSET_OUT_OF_DATE]++;
			}
		}
		return false;
	}

	std::map<std::string, StringList *>::iterator tgtIter;
	tgtIter = g_targetFilesCache.find(entryName);
	if (tgtIter == g_targetFilesCache.end()) {
		if (!skip) {
			if (g_spam) {
				printf("\nwill convert '%s':\nno target cache entry\n", entryName.c_str());
			} else {
				g_converter.reasonCount[REASON_MISSING_CACHE_ENTRY]++;
			}
		}
		return false;
	}

	int assetDirType = GetDirTypeForAsset(entryName);
#line 2093
	assert(assetDirType == ASSET_DIR_DEFAULT || assetDirType == ASSET_DIR_PLATFORM);
	VariableList *cacheList = (assetDirType == ASSET_DIR_DEFAULT) ? m_cacheListDefault : m_cacheListPlatform;
	if (!cacheList) {
		if (!skip) {
			if (g_spam) {
				printf("\nwill convert '%s':\nno gdt cache file\n", entryName.c_str());
			} else {
				g_converter.reasonCount[REASON_MISSING_CACHE_ENTRY]++;
			}
		}
		return false;
	}

	Variable *cacheVar = cacheList->GetVariable(entryName);
	if (!cacheVar) {
		if (!skip) {
			if (g_spam) {
				printf("\nwill convert '%s':\nno gdt cache entry\n", entryName.c_str());
			} else {
				g_converter.reasonCount[REASON_MISSING_CACHE_ENTRY]++;
			}
		}
		return false;
	}

	ProfBegin(PROF_ENTRY_COMPARE);
	StringBufferInit(&buf1, str1, sizeof(str1));
	StringBufferInit(&buf2, str2, sizeof(str2));
	m_var->toScript(0, &buf1);
	cacheVar->toScript(0, &buf2);
	if (strcmp(buf1.string, buf2.string) != 0) {
		ProfEnd();
		if (!skip) {
			if (g_spam) {
				printf("\nwill convert '%s':\nentry changed\n", entryName.c_str());
			} else {
				g_converter.reasonCount[REASON_ENTRY_CHANGED]++;
			}
		}
		return false;
	}
	ProfEnd();

	if (skip) {
		return true;
	}

	time_t sourceTime = 0;
	if (srcIter->second) {
		sourceFiles = srcIter->second->strings;
#line 2147
		assert(sourceFiles);
		numSourceFiles = srcIter->second->num;
#line 2151
		assert(numSourceFiles);
		for (i = 0; i < numSourceFiles; i++) {
			if (sourceFiles[i][0] == ':') {
				continue;
			}
			relfilename = sourceFiles[i];
			if (relfilename.empty()) {
				if (g_spam) {
					printf("\nwill convert '%s':\nsource cache marked dirty\n", entryName.c_str());
				} else {
					g_converter.reasonCount[REASON_CACHE_DIRTY]++;
				}
				return false;
			}
			fullPath = g_baseDir + relfilename;
			if (IsWildcardFile(relfilename.c_str())) {
				ProfBegin(PROF_FILE_WILDCARD);
				h = FindFirstFileA(fullPath.c_str(), &wfd);
				ProfEnd();
				if (h == INVALID_HANDLE_VALUE) {
					printf("\nwill convert '%s':\ncannot find '%s'\n", entryName.c_str(), fullPath.c_str());
					return false;
				}
				dir = GetFilePath(relfilename.c_str());
				do {
					file = dir + wfd.cFileName;
					int j;
					for (j = numSourceFiles - 1; j >= 0; j--) {
						if (!stricmp(sourceFiles[j], file.c_str())) {
							break;
						}
					}
					fullPath = g_baseDir + file;
					if (j < 0) {
						if (g_spam) {
							printf("\nwill convert '%s':\n'%s' is new\n", entryName.c_str(), fullPath.c_str());
						} else {
							g_converter.reasonCount[REASON_NEW_SOURCE_FILE]++;
						}
						return false;
					}
					time = GetFileTime(fullPath);
					if (!time) {
						if (g_spam) {
							printf("\nwill convert '%s':\ncannot find '%s'\n", entryName.c_str(), fullPath.c_str());
						} else {
							g_converter.reasonCount[REASON_MISSING_FILE]++;
						}
						return false;
					}
					if (!sourceTime || time > sourceTime) {
						sourceTime = time;
						newestSourceFile = fullPath;
					}
					ProfBegin(PROF_FILE_WILDCARD);
					success = FindNextFileA(h, &wfd);
					ProfEnd();
				} while (success);
				FindClose(h);
			} else {
				time = GetFileTime(fullPath);
				if (!time) {
					if (g_spam) {
						printf("\nwill convert '%s':\ncannot find '%s'\n", entryName.c_str(), fullPath.c_str());
					} else {
						g_converter.reasonCount[REASON_MISSING_FILE]++;
					}
					return false;
				}
				if (!sourceTime || time > sourceTime) {
					sourceTime = time;
					newestSourceFile = fullPath;
				}
			}
#line 2247
			assert(sourceTime);
		}
	}

	if (!tgtIter->second) {
		return true;
	}
	char **targetFiles = tgtIter->second->strings;
	assert(targetFiles);
	int numTargetFiles = tgtIter->second->num;
#line 2259
	assert(numTargetFiles);
	time_t targetTime = 0;
	for (i = 0; i < numTargetFiles; i++) {
		relfilename = targetFiles[i];
		fullPath = g_baseDir + relfilename;
		if (relfilename.empty()) {
			if (g_spam) {
				printf("\nwill convert '%s':\ntarget cache marked dirty\n", entryName.c_str());
			} else {
				g_converter.reasonCount[REASON_CACHE_DIRTY]++;
			}
			return false;
		}
		if (IsWildcardFile(relfilename.c_str())) {
			ProfBegin(PROF_FILE_WILDCARD);
			h = FindFirstFileA(fullPath.c_str(), &wfd);
			ProfEnd();
			if (h == INVALID_HANDLE_VALUE) {
				if (g_spam) {
					printf("\nwill convert '%s':\ncannot find '%s'\n", entryName.c_str(), fullPath.c_str());
				} else {
					g_converter.reasonCount[REASON_MISSING_FILE]++;
				}
				return false;
			}
			dir = GetFilePath(fullPath.c_str());
			for (;;) {
				fullPath = dir + wfd.cFileName;
				time = GetFileTime(fullPath);
				if (!time) {
					if (g_spam) {
						printf("\nwill convert '%s':\ncannot find '%s'\n", entryName.c_str(), fullPath.c_str());
					} else {
						g_converter.reasonCount[REASON_MISSING_FILE]++;
					}
					return false;
				}
				if (!targetTime || time < targetTime) {
					targetTime = time;
					oldestTargetFile = fullPath;
				}
				ProfBegin(PROF_FILE_WILDCARD);
				success = FindNextFileA(h, &wfd);
				ProfEnd();
				if (!success) {
					break;
				}
			}
			FindClose(h);
		} else {
			time = GetFileTime(fullPath);
			if (!time) {
				if (g_spam) {
					printf("\nwill convert '%s':\ncannot find '%s'\n", entryName.c_str(), fullPath.c_str());
				} else {
					g_converter.reasonCount[REASON_MISSING_FILE]++;
				}
				return false;
			}
			if (!targetTime || time < targetTime) {
				targetTime = time;
				oldestTargetFile = fullPath;
			}
		}
	}
#line 2341
	assert(targetTime);
	if (sourceTime && sourceTime > targetTime) {
		if (g_spam) {
			printf("\nwill convert '%s':\n'%s' > '%s'\n", entryName.c_str(), newestSourceFile.c_str(), oldestTargetFile.c_str());
		} else {
			g_converter.reasonCount[REASON_CHANGED_SOURCE_FILE]++;
		}
		return false;
	}

	if (!m_versionChanged) {
		return true;
	}
	SetCurrentGameDirType(assetDirType);
	for (i = 0; i < numTargetFiles; i++) {
		relfilename = targetFiles[i];
#line 2359
		assert(!relfilename.empty());
		if (!ReadTargetFileInfo(relfilename, &info)) {
			if (g_spam) {
				printf("\nwill convert '%s':\ncannot find cache file for '%s'\n", entryName.c_str(), relfilename.c_str());
			} else {
				g_converter.reasonCount[REASON_MISSING_CACHE_ENTRY]++;
			}
			return false;
		}
		if (info.version != m_version) {
			if (g_spam) {
				printf("\nwill convert '%s':\nversion changed (%d -> %d)\n", entryName.c_str(), info.version, m_version);
			} else {
				g_converter.reasonCount[REASON_NEW_VERSION]++;
			}
			return false;
		}
	}
	return true;
}

void ConvertInfo::UpdateRefToTargetFiles() {
	if (m_bUpdatedRefs) {
		return;
	}
	m_bUpdatedRefs = true;
	ProfBegin(PROF_REF_COUNT);
	for (std::map<std::string, StringList *>::iterator iter = g_targetFilesCache.begin(); iter != g_targetFilesCache.end(); iter++) {
		AddRefToTargetFilesInternal(iter->second, iter->first);
	}
	for (std::map<std::string, StringList *>::iterator iter = g_debugFilesCache.begin(); iter != g_debugFilesCache.end(); iter++) {
		AddRefToTargetFilesInternal(iter->second, iter->first);
	}
	ProfEnd();
}

static void ServerCacheConvertedFile() {
	if (!Server_StartCachingAsset()) {
		return;
	}
	if (g_newSourceFiles) {
		int num = g_newSourceFiles->num;
		for (int i = 0; i != num; i++) {
			const char *s = g_newSourceFiles->strings[i];
			if (s[0] != ':' && s[0] != '?' && !IsWildcardFile(s)) {
				if (!Server_AddSourceToAsset(s)) {
					return;
				}
			}
		}
	}
	for (std::set<std::string>::iterator iter = g_newTargetFiles.begin(), end = g_newTargetFiles.end(); iter != end; ++iter) {
		if (!Server_AddTargetToAsset(iter->c_str())) {
			return;
		}
	}
	if (Server_FinishCachingAsset()) {
		printf("Uploaded to cache.\n");
	}
}

void Converter_PrintConvertMessage(const char *action, const char *assetName, const char *typeName, int index, int count) {
	printf("%s '", action);
	SetConsoleTextAttribute(stdout_handle, FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY);
	printf("%s", assetName);
	SetConsoleTextAttribute(stdout_handle, g_defaultWinConsoleAttrib);
	printf("' (%s %i of %i)...\n", typeName, index, count);
	fflush(stdout);
}

bool ConvertInfo::ConvertAsset() {
	std::string entryName;
	ConvertValueImpl import;

	entryName = m_var->m_name;
#line 2465
	assert(!g_newTargetFiles.size());
	assert(!g_changedTargetFiles.size());
	assert(!g_newDebugFiles.size());
	assert(!g_newSourceFiles);

	if (g_spam) {
		printf("\n");
	}
	for (unsigned int i = 0; i < m_RelativeTargetDirectory.size(); i++) {
		CreatePath(g_baseGameSrcCachePath[ASSET_DIR_DEFAULT], g_gamedir[ASSET_DIR_CURRENT] + m_RelativeTargetDirectory[i]);
		CreatePath(g_baseGameTgtCachePath[ASSET_DIR_DEFAULT], g_gamedir[ASSET_DIR_CURRENT] + m_RelativeTargetDirectory[i]);
		CreatePath(g_baseDir, g_gamedir[ASSET_DIR_CURRENT] + m_RelativeTargetDirectory[i]);
	}

	import.m_next = 0;
	import.SetVariable(m_var);
	import.m_info = this;
	import.version = 2;
	m_error = false;
	PreConvert();

	const char *relfilename = ((ValueData *)m_var->m_value)->m_gdfName.c_str();
	if (*relfilename) {
		char newFilename[2048];
		newFilename[0] = ':';
#line 2494
		assert(strlen( relfilename ) < sizeof( newFilename ) - 1);
		strcpy(newFilename + 1, relfilename);
		AddCacheFile(&g_newSourceFiles, newFilename, false);
	}

	if (g_serverCacheUse && Server_SelectAsset(&import, m_version, m_dllIndex)) {
		if (!Server_FetchCachedAsset()) {
			Converter_PrintConvertMessage("Converting", entryName.c_str(), m_typeName.c_str(), m_convertIndex, m_convertCount);
			ProfBegin(PROF_DLL_CONVERT);
			bool failed = (Convert(&import) != 0);
			ProfEnd();
			if (failed) {
				m_error = true;
			} else if (g_serverCacheUpload) {
				ServerCacheConvertedFile();
			}
		} else {
			Converter_PrintConvertMessage("Retrieved", entryName.c_str(), m_typeName.c_str(), m_convertIndex, m_convertCount);
		}
	} else {
		Converter_PrintConvertMessage("Converting", entryName.c_str(), m_typeName.c_str(), m_convertIndex, m_convertCount);
		g_serverCacheUse = false;
		ProfBegin(PROF_DLL_CONVERT);
		bool failed = (Convert(&import) != 0);
		ProfEnd();
		if (failed) {
			m_error = true;
		}
	}

	PostConvert();

	FilterTargetFiles(entryName, &g_targetFilesCache, &g_newTargetFiles, &g_saveTargetFilesCache);
	FilterTargetFiles(entryName, &g_debugFilesCache, &g_newDebugFiles, &g_saveDebugFilesCache);
	RemoveRefToTargetFiles(entryName, &g_targetFilesCache, &g_saveTargetFilesCache);
	RemoveRefToTargetFiles(entryName, &g_debugFilesCache, &g_saveDebugFilesCache);
	SetTargetFiles(entryName, &g_saveTargetFilesCache, &g_targetFilesCache, &g_newTargetFiles, true);
	SetTargetFiles(entryName, &g_saveDebugFilesCache, &g_debugFilesCache, &g_newDebugFiles, false);

	ProfBegin(PROF_MARKFILES);
	import.RecordTargetFiles();
	ProfEnd();

	g_newTargetFiles.clear();
	g_changedTargetFiles.clear();
	g_newDebugFiles.clear();

	if (m_error) {
		RemoveRefToTargetFiles(entryName, &g_targetFilesCache, &g_saveTargetFilesCache);
		if (g_newSourceFiles) {
#line 2557
			assert(g_newSourceFiles->num);
			if (g_newSourceFiles->strings[0][0] == ':') {
				g_newSourceFiles->strings[0][0] = '?';
				g_saveSourceFilesCache = true;
				g_sourceFilesCache[entryName] = g_newSourceFiles;
			} else {
				free(g_newSourceFiles);
			}
		}
		LogError();
	} else {
		g_saveSourceFilesCache = true;
		g_sourceFilesCache[entryName] = g_newSourceFiles;
	}
	g_newSourceFiles = 0;
	return !m_error;
}

static void SaveAllCacheFiles() {
	if (g_saveSourceFilesCache) {
		SaveCacheFiles(g_sourceFilesCache, g_sourceCacheName);
		g_saveSourceFilesCache = false;
	}
	if (g_saveTargetFilesCache) {
		SaveCacheFiles(g_targetFilesCache, g_targetCacheName);
		g_saveTargetFilesCache = false;
	}
	if (g_saveDebugFilesCache) {
		SaveCacheFiles(g_debugFilesCache, g_debugCacheName);
		g_saveDebugFilesCache = false;
	}
}

static void GetUnreferencedFilesCache(std::map<std::string, StringList *> *filesCache, std::map<std::string, Variable *> *varSet, std::set<std::string> *oldFilesCache) {
	std::map<std::string, StringList *>::const_iterator end;
	end = filesCache->end();
	std::map<std::string, Variable *>::iterator varEnd;
	varEnd = varSet->end();
	for (std::map<std::string, StringList *>::iterator iter2 = filesCache->begin(); iter2 != end; iter2++) {
		if (varSet->find(iter2->first) != varEnd) {
			continue;
		}
		oldFilesCache->insert(iter2->first);
	}
}

static void ErrorDllLoad(int err, std::string dllPath) {
	switch (err) {
	case 0:
		break;
	case -1:
		Error(va("Could not find '%s'\n", dllPath.c_str()));
		break;
	case -2:
		Error(va("Failed to load '%s'\n", dllPath.c_str()));
		break;
	case -3:
		Error(va("ERROR: Could not find 'Convert' in '%s'\n", dllPath.c_str()));
		break;
	default:
		Error(va("Failed to load '%s'\n", dllPath.c_str()));
		break;
	}
}

static int LoadDll(std::string dllPath, HINSTANCE *library) {
#line 2749
	assert(library);
	struct _stat st;
	if (_stat(dllPath.c_str(), &st) != 0) {
		return -1;
	}
	*library = LoadLibraryA(dllPath.c_str());
	if (!*library) {
		return -2;
	}
	if (!GetProcAddress(*library, "Convert")) {
		return -3;
	}
	return 0;
}

static HINSTANCE FindLoadDll(std::string dllName) {
	HINSTANCE library;
	std::string dllPath;
	dllPath = g_baseDir + "deffiles" + "/" + dllName + ".dll";
	int err = LoadDll(dllPath, &library);
	if (err) {
		ErrorDllLoad(err, dllPath);
		return 0;
	}
	return library;
}

static bool IsValidPlatform(std::string &name) {
	std::string prefix;
#line 2790
	assert(g_platform != CONVERTER_PLATFORM_NOT_SET);
	if (name.find(':') == std::string::npos) {
		return true;
	}
	for (int i = 0; i < 4; i++) {
		prefix = g_platformNames[i] + ':';
		if (!strnicmp(name.c_str(), prefix.c_str(), prefix.length())) {
			return g_platform == i;
		}
	}
	Error(va("Unknown platform [%s]\n", name.c_str()));
	return false;
}

static void ProcessAllGdtFiles() {
	if (g_processedAllGdtFiles) {
		return;
	}
	g_processedAllGdtFiles = 1;
	ProcessAllGdtDirs(AddConvertFile);
}

static void AddChangeListAssets(std::set<std::string> *singleConvertAssetList) {
	std::string entryName;
#line 2829
	assert(singleConvertAssetList);
	if (!g_changeList.size()) {
		return;
	}
	std::map<std::string, StringList *>::iterator end = g_sourceFilesCache.end();
	std::set<std::string>::iterator clEnd = g_changeList.end();
	for (std::map<std::string, StringList *>::iterator iter = g_sourceFilesCache.begin(); iter != end; iter++) {
		StringList *list = iter->second;
		if (!list) {
			continue;
		}
		for (int i = 0; i < list->num; i++) {
			if (g_changeList.find(list->strings[i]) == clEnd) {
				continue;
			}
			entryName = iter->first;
			singleConvertAssetList->insert(entryName);
		}
	}
}

static void AddTargetFilesToDerivedChangeList(std::string entryName) {
	std::map<std::string, StringList *>::iterator iter = g_targetFilesCache.find(entryName);
	if (iter == g_targetFilesCache.end()) {
		return;
	}
	if (!iter->second) {
		return;
	}
	char **targetFiles = iter->second->strings;
#line 2872
	assert(targetFiles);
	int numTargetFiles = iter->second->num;
#line 2876
	assert(numTargetFiles);
	for (int i = 0; i < numTargetFiles; i++) {
		g_derivedChangeList.insert(targetFiles[i]);
	}
}

static void Converter_ClearWillConvertInfo() {
	for (int i = 0; i < REASON_COUNT; i++) {
		g_converter.reasonCount[i] = 0;
	}
}

static void Converter_PrintWillConvertInfo() {
	for (int i = 0; i < REASON_COUNT; i++) {
		if (g_converter.reasonCount[i] > 0) {
			printf("Converting %d assets, reason: '%s'\n", g_converter.reasonCount[i], reasonNames[i]);
		}
	}
}

static void DoConvertPass(const std::string &gdfName, std::set<std::string> *singleConvertAssetList, DefFileEntry *deffile, int pass) {
	ConvertInfo convertInfo;
	std::string cacheFilename;
	std::string gdfFile;
	std::set<std::string> unreferenced;
	std::map<std::string, VariableList *>::iterator deffileAssetListEntry;
	std::map<std::string, VariableList *>::iterator cachedAssetListEntry;
	std::string versionFilename;
	std::string assetName;
	std::string entryName;
	std::string altSrc1;
	std::string altSrc2;
	std::string dllName;

	gdfFile = gdfName;
	char passExt[16];
	if (pass) {
		sprintf(passExt, ".%i", pass);
		gdfFile += passExt;
	} else {
		passExt[0] = 0;
	}

	bool isShare = deffile->dllIsAll.at(pass);
	int dirType = isShare ? ASSET_DIR_SHARE : ASSET_DIR_PLATFORM;
	g_gamedir[ASSET_DIR_DEFAULT] = g_gamedir[dirType];
	g_baseGameSrcCachePath[ASSET_DIR_DEFAULT] = g_baseGameSrcCachePath[dirType];
	g_baseGameTgtCachePath[ASSET_DIR_DEFAULT] = g_baseGameTgtCachePath[dirType];

	g_sourceCacheName = g_baseGameSrcCachePath[ASSET_DIR_DEFAULT] + gdfFile + ".src";
	g_targetCacheName = g_baseGameTgtCachePath[ASSET_DIR_DEFAULT] + gdfFile + ".trg";
	g_debugCacheName = g_baseGameTgtCachePath[ASSET_DIR_DEFAULT] + gdfFile + ".dbg";

	int altDirType = !isShare;
	altSrc1 = g_baseGameSrcCachePath[altDirType] + gdfFile + ".src";
	altSrc2 = g_baseGameSrcCachePath[altDirType] + gdfFile + ".src";
	if (!singleConvertAssetList && FileExists(altSrc1.c_str())) {
		if (g_spam) {
			printf("\n'%s' target directory moved ('%s' -> '%s')\n",
				gdfName.c_str(), g_gamedir[altDirType].c_str(), g_gamedir[dirType].c_str());
		}
		ProfBegin(PROF_FILE_DELETE);
		DeleteFileA(altSrc1.c_str());
		DeleteFileA(altSrc2.c_str());
		ProfEnd();
	}

	if (g_bClean) {
		ProfBegin(PROF_FILE_DELETE);
		DeleteFileA(g_sourceCacheName.c_str());
		ProfEnd();
	}

#line 2985
	assert(g_convertEntries.empty());
	assert(g_timeEntries.empty());
	assert(g_referencedEntries.empty());
	assert(g_sourceFilesCache.empty());
	assert(g_targetFilesCache.empty());
	assert(g_debugFilesCache.empty());
#line 2992
	assert(!g_saveSourceFilesCache);

	LoadCacheFiles(g_sourceFilesCache, g_sourceCacheName);

	std::set<std::string>::iterator singleConvertAssetListIter;
	if (singleConvertAssetList) {
		AddChangeListAssets(singleConvertAssetList);
		for (singleConvertAssetListIter = singleConvertAssetList->begin(); singleConvertAssetListIter != singleConvertAssetList->end(); ++singleConvertAssetListIter) {
			assetName = *singleConvertAssetListIter;
			if (!IsValidPlatform(assetName)) {
				continue;
			}
			std::map<std::string, StringList *>::iterator srcIt = g_sourceFilesCache.find(assetName);
			if (srcIt != g_sourceFilesCache.end() && srcIt->second && srcIt->second->num &&
				(srcIt->second->strings[0][0] == ':' || srcIt->second->strings[0][0] == '?')) {
				AddConvertFile(srcIt->second->strings[0] + 1);
				deffileAssetListEntry = g_typeLists.find(gdfName);
				if (deffileAssetListEntry == g_typeLists.end() || !deffileAssetListEntry->second || !deffileAssetListEntry->second->GetVariable(assetName)) {
					ProcessAllGdtFiles();
					ClearSourceCacheFile(assetName);
				}
			} else {
				ProcessAllGdtFiles();
				ClearSourceCacheFile(assetName);
			}
		}
	} else {
		ProcessAllGdtFiles();
	}

	deffileAssetListEntry = g_typeLists.find(gdfName);
	VariableList *varList = (deffileAssetListEntry != g_typeLists.end()) ? deffileAssetListEntry->second : NULL;
	if (!varList) {
		if (!singleConvertAssetList) {
			ProfBegin(PROF_FILE_DELETE);
			DeleteFileA(g_sourceCacheName.c_str());
			ProfEnd();
		}
#line 3046
		assert(!g_saveSourceFilesCache);
		ClearCacheFiles(g_sourceFilesCache);
		return;
	}

	cachedAssetListEntry = g_cacheTypeListsPlatform.find(gdfName);
	VariableList *cacheListPlatform = (cachedAssetListEntry != g_cacheTypeListsPlatform.end()) ? cachedAssetListEntry->second : NULL;
	VariableList *cacheListDefault;
	if (isShare) {
		cachedAssetListEntry = g_cacheTypeListsShare.find(gdfName);
		cacheListDefault = (cachedAssetListEntry != g_cacheTypeListsShare.end()) ? cachedAssetListEntry->second : NULL;
	} else {
		cacheListDefault = cacheListPlatform;
	}

	DeleteFileA((g_baseGameSrcCachePath[altDirType] + gdfFile).c_str());
	versionFilename = g_baseGameSrcCachePath[ASSET_DIR_DEFAULT] + gdfFile;
	int oldVersion = ReadDeffileVersion(versionFilename);
	convertInfo.m_versionChanged = (deffile->version != oldVersion);
	if (convertInfo.m_versionChanged && g_spam) {
		printf("\n'%s' version change (%d -> %d)\n", gdfName.c_str(), oldVersion, deffile->version);
	}
	convertInfo.m_gdfName = gdfName;
	convertInfo.m_version = deffile->version;
	convertInfo.m_cacheListDefault = cacheListDefault;
	convertInfo.m_cacheListPlatform = cacheListPlatform;
	convertInfo.m_bUpdatedRefs = false;
	convertInfo.m_error = false;

#line 3081
	assert(!g_saveTargetFilesCache);
	assert(!g_saveDebugFilesCache);

	LoadCacheFiles(g_targetFilesCache, g_targetCacheName);
	LoadCacheFiles(g_debugFilesCache, g_debugCacheName);

	if (!singleConvertAssetList) {
		std::set<std::string>::iterator iter3;
		varList->InitSet();
		GetUnreferencedFilesCache(&g_targetFilesCache, &varList->set, &unreferenced);
		for (iter3 = unreferenced.begin(); iter3 != unreferenced.end(); ++iter3) {
			convertInfo.RemoveRefToTargetFiles(*iter3, &g_targetFilesCache, &g_saveTargetFilesCache);
		}
		unreferenced.clear();

		GetUnreferencedFilesCache(&g_debugFilesCache, &varList->set, &unreferenced);
		iter3 = unreferenced.begin();
		while (iter3 != unreferenced.end()) {
			convertInfo.RemoveRefToTargetFiles(*iter3, &g_debugFilesCache, &g_saveDebugFilesCache);
			++iter3;
		}
		unreferenced.clear();

		GetUnreferencedFilesCache(&g_sourceFilesCache, &varList->set, &unreferenced);
		for (iter3 = unreferenced.begin(); iter3 != unreferenced.end(); ++iter3) {
			RemoveSourceCacheFile(*iter3);
		}
		unreferenced.clear();
	}

	convertInfo.m_convertCount = 0;
	if (!g_spam) {
		Converter_ClearWillConvertInfo();
	}

	for (convertInfo.m_var = varList->m_head.m_next; convertInfo.m_var != &varList->m_head; convertInfo.m_var = convertInfo.m_var->m_next) {
		entryName = convertInfo.m_var->m_name;
		if (!IsValidPlatform(entryName)) {
			continue;
		}
		bool skip = (singleConvertAssetList && singleConvertAssetList->find(entryName) == singleConvertAssetList->end());
		if (!convertInfo.UpToDate(skip)) {
			ClearSourceCacheFile(entryName);
			if (!skip) {
				g_convertEntries[entryName] = 1;
				convertInfo.m_convertCount++;
				continue;
			}
		}
		g_convertEntries[entryName] = 0;
	}

	if (!g_spam) {
		Converter_PrintWillConvertInfo();
	}

	if (!singleConvertAssetList && convertInfo.m_versionChanged) {
		SaveAllCacheFiles();
		WriteDeffileVersion(versionFilename, deffile->version);
	}

	if (convertInfo.m_convertCount) {
		dllName = deffile->dlls.at(pass);
		ProfBegin(PROF_DLL_LOAD);
		HINSTANCE dll = FindLoadDll(dllName);
		ProfEnd();
		if (!dll) {
			printf("Convert DLL \"%s\" could not be loaded.\n", dllName.c_str());
		} else {
			ProfBegin(PROF_DLL_LOAD);
			convertInfo.Convert = (ConvertFunc)GetProcAddress(dll, "Convert");
			ProfEnd();
#line 3160
			assert(convertInfo.Convert);
			convertInfo.m_dllIndex = pass;
			convertInfo.m_SourceDirectory = g_baseDir + deffile->sourceDir;
			convertInfo.m_RelativeTargetDirectory.clear();
			for (unsigned int i = 0; i < deffile->targetDirs.size(); i++) {
				convertInfo.m_RelativeTargetDirectory.push_back(deffile->targetDirs[i].dir);
			}
			g_gamedir[ASSET_DIR_CURRENT] = g_gamedir[ASSET_DIR_DEFAULT];
			g_baseGameSrcCachePath[ASSET_DIR_CURRENT] = g_baseGameSrcCachePath[ASSET_DIR_DEFAULT];
			g_baseGameTgtCachePath[ASSET_DIR_CURRENT] = g_baseGameTgtCachePath[ASSET_DIR_DEFAULT];
			convertInfo.BuildTargetDirectoryList(deffile);
			g_abort = false;
			convertInfo.m_typeName = deffile->name;
			convertInfo.m_convertIndex = 0;
			for (convertInfo.m_var = varList->m_head.m_next;
				convertInfo.m_var != &varList->m_head && !g_abort;
				convertInfo.m_var = convertInfo.m_var->m_next) {
				if (!IsValidPlatform(convertInfo.m_var->m_name)) {
					continue;
				}
				std::map<std::string, unsigned char>::iterator convertEntry;
				convertEntry = g_convertEntries.find(convertInfo.m_var->m_name);
#line 3186
				assert(convertEntry != g_convertEntries.end());
				if (convertEntry->second == 1) {
					convertInfo.m_convertIndex++;
					if (isShare) {
						int assetDirType = GetDirTypeForAsset(convertInfo.m_var->m_name);
						if (SetCurrentGameDirType(assetDirType)) {
							convertInfo.BuildTargetDirectoryList(deffile);
						}
					}
					convertEntry->second = convertInfo.ConvertAsset() ? 0 : 2;
				}
			}
			ProfBegin(PROF_DLL_LOAD);
			FreeLibrary(dll);
			ProfEnd();
		}
	}

	if (singleConvertAssetList) {
		for (singleConvertAssetListIter = singleConvertAssetList->begin(); singleConvertAssetListIter != singleConvertAssetList->end(); ++singleConvertAssetListIter) {
			assetName = *singleConvertAssetListIter;
			if (IsValidPlatform(assetName)) {
				AddTargetFilesToDerivedChangeList(assetName);
			}
		}
	}

	SaveAllCacheFiles();
	g_timeEntries.clear();
	g_convertEntries.clear();
	g_referencedEntries.clear();
	ClearCacheFiles(g_targetFilesCache);
	ClearCacheFiles(g_debugFilesCache);
	ClearCacheFiles(g_sourceFilesCache);
}

void ConsoleColorInit() {
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	stdout_handle = GetStdHandle(STD_OUTPUT_HANDLE);
	GetConsoleScreenBufferInfo(stdout_handle, &csbi);
	g_defaultWinConsoleAttrib = csbi.wAttributes;
}

static void ConvertGdf(const std::string &gdfName, std::set<std::string> *singleConvertAssetList) {
	if (g_spam) {
		printf("Converting '%s'...\n", gdfName.c_str());
	}
	ParseDefFiles(gdfName);
	std::map<std::string, DefFileEntry *>::iterator it;
	it = g_defByFile.find(gdfName);
	if (it == g_defByFile.end()) {
		return;
	}
	DefFileEntry *deffile = it->second;
#line 3257
	assert(deffile);
	if (deffile->dlls.empty()) {
		printf("No convert DLL Specified.\n");
		return;
	}
	for (unsigned int i = 0; i < deffile->dlls.size(); i++) {
		if (g_spam && deffile->dlls.size() > 1) {
			printf("  pass %i of %i on '%s'...\n", i + 1, deffile->dlls.size(), gdfName.c_str());
		}
		DoConvertPass(gdfName, singleConvertAssetList, deffile, i);
	}
}

static void CompareChangeList(std::string gdfName) {
#line 3288
	assert(g_processChangeList);
	if (g_singleConvertData.find(gdfName) == g_singleConvertData.end()) {
		g_singleConvertData[gdfName] = new std::set<std::string>();
	}
	std::map<std::string, VariableList *>::iterator clIt;
	std::map<std::string, VariableList *>::iterator typeIt;
	typeIt = g_typeLists.find(gdfName);
	VariableList *varList = (typeIt != g_typeLists.end()) ? typeIt->second : NULL;
	if (!varList) {
		return;
	}
	std::set<std::string> *singleConvertAssetList = g_singleConvertData[gdfName];
#line 3299
	assert(singleConvertAssetList);

	clIt = g_changeListTypeLists.find(gdfName);
	VariableList *changeListVars = (clIt != g_changeListTypeLists.end()) ? clIt->second : NULL;

	for (Variable *var = varList->m_head.m_next; var != &varList->m_head; var = var->m_next) {
		Variable *oldVar = changeListVars ? changeListVars->GetVariable(var->m_name) : NULL;
		if (oldVar) {
			ProfBegin(PROF_ENTRY_COMPARE);
			char buf1Data[20000];
			char buf2Data[20000];
			stringBuffer buf1, buf2;
			StringBufferInit(&buf1, buf1Data, sizeof(buf1Data));
			StringBufferInit(&buf2, buf2Data, sizeof(buf2Data));
			var->toScript(0, &buf1);
			oldVar->toScript(0, &buf2);
			ProfEnd();
			if (!strcmp(buf1.string, buf2.string)) {
				continue;
			}
		}
		singleConvertAssetList->insert(var->m_name);
	}
}

static void CompareChangeList() {
	FILE *fp = fopen(stageGdfList, "rt");
	if (!fp) {
		printf("'%s' not found\n", stageGdfList);
		return;
	}
	char buf[1024];
	char *line;
	while ((line = NextFileInList(fp, buf, sizeof(buf))) != NULL) {
		CompareChangeList(line);
	}
	fclose(fp);
}

static void DoConvert() {
	FILE *fp = fopen(stageGdfList, "rt");
	if (!fp) {
		printf("'%s' not found\n", stageGdfList);
		return;
	}
	char buf[1024];
	char *line;
	if (g_singleConvertData.size()) {
		while ((line = NextFileInList(fp, buf, sizeof(buf))) != NULL) {
			if (g_skipGdfNames.find(line) != g_skipGdfNames.end()) {
				break;
			}
			std::map<std::string, std::set<std::string> *>::iterator it;
			it = g_singleConvertData.find(line);
			if (it == g_singleConvertData.end()) {
#line 3379
				assert(!g_processChangeList);
				continue;
			}
			ConvertGdf(line, it->second);
		}
	} else {
#line 3388
		assert(!g_processChangeList);
		while ((line = NextFileInList(fp, buf, sizeof(buf))) != NULL) {
			if (g_skipGdfNames.find(line) != g_skipGdfNames.end()) {
				break;
			}
			ConvertGdf(line, NULL);
		}
	}
	fclose(fp);
}

static void RemoveAssetListFromConvertList(const std::string &filename, std::map<std::string, VariableList *> *typeLists) {
	for (std::map<std::string, VariableList *>::iterator it = typeLists->begin(); it != typeLists->end(); ++it) {
		VariableList *varList = it->second;
		for (Variable *var = varList->m_head.m_next; var != &varList->m_head; ) {
			Variable *next = var->m_next;
			if (((ValueData *)var->m_value)->m_gdfName == filename) {
				var->Remove();
				delete var;
				varList->ResetVariableWalk();
			}
			var = next;
		}
	}
}

static void RemoveConvertFile(const std::string &filename) {
	char canonical[2048];
	CreateCanonicalFilename(canonical, filename.c_str(), sizeof(canonical));
	std::map<std::string, GdtBuffer>::iterator it = g_convertFileNames.find(canonical);
	if (it == g_convertFileNames.end()) {
		return;
	}
	g_convertFileNames.erase(it);
	RemoveAssetListFromConvertList(canonical, &g_typeLists);
	RemoveAssetListFromConvertList(canonical, &g_cacheTypeListsPlatform);
	RemoveAssetListFromConvertList(canonical, &g_cacheTypeListsShare);
}

static void AddIndividualAssetToConvertList(const std::string &filename, std::map<std::string, VariableList *> *typeLists, Variable *variable) {
	std::string gdfName;
#line 3457
	assert(variable->m_type->CastTypeData());
	gdfName = ((ValueData *)variable->m_value)->m_typeName;
	std::map<std::string, VariableList *>::iterator it = typeLists->find(gdfName);
	VariableList *varList;
	if (it == typeLists->end()) {
		varList = new VariableList();
		(*typeLists)[gdfName] = varList;
	} else {
		varList = it->second;
	}
	Variable *existing = varList->GetVariable(variable->m_name);
	if (existing) {
		Error(va("'%s' in '%s' and '%s' is a duplicate\n",
			variable->m_name.c_str(), filename.c_str(),
			((ValueData *)existing->m_value)->m_gdfName.c_str()));
		return;
	}
	Variable *newVar = varList->CreateVariable(variable->m_name, variable->m_type);
	newVar->m_value = variable->m_value;
	newVar->m_value->m_parent = newVar;
	((ValueData *)newVar->m_value)->m_gdfName = filename;
	variable->m_value = NULL;
}

static void MoveAssetListToConvertList(const std::string &filename, std::map<std::string, VariableList *> *typeLists, VariableList *varList) {
	for (Variable *var = varList->m_head.m_next; var != &varList->m_head; var = var->m_next) {
		AddIndividualAssetToConvertList(filename, typeLists, var);
	}
}

static void AddAssetsFromGdtToConvertList(std::map<std::string, VariableList *> *typeLists, const std::string &filename, GdtBuffer *pBuf) {
	std::string relName;
	ProfBegin(PROF_FILE_OPEN);
	FILE *fp = fopen(filename.c_str(), "rb");
	ProfEnd();
	if (!fp) {
		return;
	}

	ProfBegin(PROF_FILE_SEEK);
	fseek(fp, 0, SEEK_END);
	int len = ftell(fp);
	if (len <= 0) {
		ProfEnd();
		ProfBegin(PROF_FILE_OPEN);
		fclose(fp);
		ProfEnd();
		return;
	}
	fseek(fp, 0, SEEK_SET);
	ProfEnd();

	char *buf = (char *)malloc(len + 1);
	const char *p = buf;
	ProfBegin(PROF_FILE_READ);
	if ((int)fread((void *)p, 1, len, fp) != len) {
		ProfEnd();
		free(buf);
		Error(va("Short read in AddAssetsFromGdtToConvertList of '%s'\n", filename.c_str()));
		ProfBegin(PROF_FILE_OPEN);
		fclose(fp);
		ProfEnd();
		return;
	}
	ProfEnd();
	ProfBegin(PROF_FILE_OPEN);
	fclose(fp);
	ProfEnd();

	buf[len] = 0;
	TypeData *typeData = new TypeData();
	TypeMap *typeMap = new TypeMap();
	typeMap->m_type = typeData;
	Variable *rootVar = typeMap->CreateVariable();
	if (!rootVar->fromScript(&p)) {
		std::string lineText, caretLine;
		int line;
		COM_RestoreParseSession(&p);
		GetErrorLineInfo(buf, p, &line, &lineText, &caretLine);
		Error(va("Error in parsing '%s' on line %d:\n%s\n%s\n\n",
			filename.c_str(), line, lineText.c_str(), caretLine.c_str()));
		free(buf);
		delete rootVar;
		return;
	}

	if (!pBuf) {
		free(buf);
	} else {
#line 3574
		assert(!pBuf->buf);
		pBuf->buf = buf;
		pBuf->len = len;
	}

	relName = MakeRelativePath(g_baseDir, filename);
	char canonical[2048];
	CreateCanonicalFilename(canonical, relName.c_str(), sizeof(canonical));
	MoveAssetListToConvertList(canonical, typeLists, &((ValueMap *)rootVar->m_value)->m_list);
	delete rootVar;
}

static void AddConvertFileInternal(std::string filename, bool bChangeList) {
	char canonical[2048];
	CreateCanonicalFilename(canonical, filename.c_str(), sizeof(canonical));
	if (g_convertFileNames.find(canonical) != g_convertFileNames.end()) {
		return;
	}
	GdtBuffer emptyBuf = { NULL, 0 };
	g_convertFileNames[canonical] = emptyBuf;
	if (g_spam) {
		printf("Adding '%s'...\n", canonical);
	}

#line 3605
	assert(!g_preprocess);
	g_preprocess = true;

	std::map<std::string, GdtBuffer>::iterator i;
	i = g_convertFileNames.find(canonical);
#line 3609
	assert(i != g_convertFileNames.end());

	AddAssetsFromGdtToConvertList(&g_typeLists, g_baseDir + canonical, &i->second);

	assert(!g_cacheEntry);
	g_cacheEntry = true;

	AddAssetsFromGdtToConvertList(&g_cacheTypeListsPlatform, g_baseGameSrcCachePath[ASSET_DIR_PLATFORM] + canonical, NULL);
	AddAssetsFromGdtToConvertList(&g_cacheTypeListsShare, g_baseGameSrcCachePath[ASSET_DIR_SHARE] + canonical, NULL);
	if (bChangeList) {
		AddAssetsFromGdtToConvertList(&g_changeListTypeLists, g_baseChangeListCachePath + canonical, NULL);
	}

	assert(g_cacheEntry);
	g_cacheEntry = false;
#line 3625
	assert(g_preprocess);
	g_preprocess = false;
}

static void AddConvertFile(const std::string &filename) {
	AddConvertFileInternal(filename, false);
}

static void CacheConvertListForDirType(std::string filename, int dirType, char *buf, int len) {
	std::string outPath;
	CreatePath(g_baseGameSrcCachePath[dirType], filename);
	outPath = g_baseGameSrcCachePath[dirType] + filename;
	ProfBegin(PROF_FILE_OPEN);
	FILE *fp = fopen(outPath.c_str(), "wb");
	ProfEnd();
	if (!fp) {
		return;
	}
	ProfBegin(PROF_FILE_WRITE);
	if ((int)fwrite(buf, 1, len, fp) != len) {
		ProfEnd();
		Error(va("Short write in CacheConvertList of '%s'\n", filename.c_str()));
	} else {
		ProfEnd();
	}
	ProfBegin(PROF_FILE_OPEN);
	fclose(fp);
	ProfEnd();
}

void CacheConvertList(std::string filename, GdtBuffer *pBuf) {
	std::string outPath;
	char *buf = pBuf->buf;
	if (!buf) {
		return;
	}
	int len = pBuf->len;
	CacheConvertListForDirType(filename, ASSET_DIR_PLATFORM, buf, len);
	CacheConvertListForDirType(filename, ASSET_DIR_SHARE, buf, len);
	free(buf);
	pBuf->buf = NULL;
	pBuf->len = 0;
}

static void CacheConvert() {
	if (!g_convertFileNames.size()) {
		return;
	}
	if (g_spam) {
		printf("Caching converted files...\n");
	}
	for (std::map<std::string, GdtBuffer>::iterator it = g_convertFileNames.begin(); it != g_convertFileNames.end(); it++) {
		CacheConvertList(it->first, &it->second);
	}
}

static std::string GetCleanGameDir(const char *gamedir) {
	char buf[2048];
	CreateCanonicalFilename(buf, gamedir, sizeof(buf));
	char *p = &buf[strlen(buf) - 1];
	while (p >= buf && *p == '/') {
		*p-- = '\0';
	}
	return std::string(buf) + "/";
}

static void OnExit() {
	SaveAllCacheFiles();
}

static void Finish() {
	if (g_bPause) {
		if (g_errorCount) {
			printf("\nConversion failed with %d errors.", g_errorCount);
		} else {
			printf("\nConversion done.");
		}
		printf(" Hit key to continue.\n");
		fflush(stdout);
		ProfPause();
		_getch();
		ProfResume();
		g_bPause = false;
	} else {
		fflush(stdout);
	}
}

static void SetPlatform() {
	g_gamedir[ASSET_DIR_SHARE] = g_gamedir[ASSET_DIR_PLATFORM];
	g_platform = CONVERTER_PLATFORM_PC;
}

static void CommandLineHelp() {
	fprintf(stderr,
		"\n\nValid parameters are:\n"
		"  build all\n"
		"  clean all\n"
		"  -nospam\n"
		"  -gamedir <game dir path>\n"
		"  -nocachedownload\n"
		"  -cacheupload <password>\n"
		"  -cachesqlserver <server name>\n"
		"  -cachesqldb <db name>\n"
		"  -cachefilepath <filepath>\n"
		"  -cacheprefix <depot name prefix>\n"
		"  -skiptype <asset type>\n"
		"  -single <asset type> <asset name>\n"
		"  -verbose\n"
		"  -changelist\n"
		"  -zonesoundvars <loadspec,loadspec,...>\n"
		"  -y\n"
		"  -n\n");
	fflush(stderr);
	printf("Conversion failed due to invalid or missing parameter(s).\n Hit key to continue.\n");
	fflush(stdout);
	if (!g_neverAbort && !g_alwaysAbort) {
		ProfPause();
		_getch();
		ProfResume();
	}
}

static void SetDefaultParms() {
#line 3836
	assert(!g_cacheSqlServer.length());
	assert(!g_cacheSqlDb.length());
	assert(!g_cacheFilePath.length());
	assert(!g_cacheAcceptablePrefix.length());
	g_gamedir[ASSET_DIR_PLATFORM] = "raw/";
	g_bPause = true;
	g_serverCacheUse = true;
	g_serverCacheUpload = false;
}

static bool CheckSufficientParms() {
	bool ok = true;
	if (g_serverCacheUse) {
		if (!g_cacheSqlServer.length()) {
			ok = false;
			fprintf(stderr, "ERROR! cache enabled, yet -cachesqlserver not specified!\n");
		}
		if (!g_cacheSqlDb.length()) {
			ok = false;
			fprintf(stderr, "ERROR! cache enabled, yet -cachesqldb not specified!\n");
		}
		if (!g_cacheFilePath.length()) {
			ok = false;
			fprintf(stderr, "ERROR! cache enabled, yet -cachefilepath not specified!\n");
		}
		if (!g_cacheAcceptablePrefix.length()) {
			ok = false;
			fprintf(stderr, "ERROR! cache enabled, yet -cacheprefix not specified!\n");
		}
	}
	return ok;
}

static void ParseChangeList() {
	std::string path;
	g_processChangeList = true;
	path = g_baseChangeListCachePath + "changelist.txt";
	FILE *fp = fopen(path.c_str(), "rt");
	if (!fp) {
		printf("'%s' not found\n", path.c_str());
		return;
	}
	char buf[1024];
	char *line;
	while ((line = NextFileInList(fp, buf, sizeof(buf))) != NULL) {
		g_rawChangeList.insert(line);
	}
	fclose(fp);
}

static void InitChangeList() {
	std::string fullPath, relPath;
	for (std::set<std::string>::iterator it = g_rawChangeList.begin(); it != g_rawChangeList.end(); ++it) {
		fullPath = *it;
		relPath = MakeRelativePath(g_baseDir, fullPath);
		if (relPath.empty()) {
			printf("file '%s' is not under '%s'\n", fullPath.c_str(), g_baseDir.c_str());
		} else if (strstr(relPath.c_str(), ".gdt")) {
			AddConvertFileInternal(relPath, true);
		} else {
			g_changeList.insert(relPath);
			g_derivedChangeList.insert(relPath);
		}
	}
}

static bool ParseParms(int argc, char *argv[]) {
	std::string singleGdfName;
	for (int i = 1; i < argc; i++) {
		if (!stricmp(argv[i], "-gamedir")) {
			if (++i >= argc) return false;
			g_gamedir[ASSET_DIR_PLATFORM] = GetCleanGameDir(argv[i]);
		} else if (!stricmp(argv[i], "-nospam")) {
			g_spam = false;
		} else if (!stricmp(argv[i], "-verbose")) {
			g_bVerbose = 1;
		} else if (!stricmp(argv[i], "build")) {
			if (++i >= argc) return false;
			g_bClean = 0;
			if (stricmp(argv[i], "all")) {
				printf("WARNING: building a specific gdf file is deprecated\n");
			}
		} else if (!stricmp(argv[i], "clean")) {
			if (++i >= argc) return false;
			g_bClean = 1;
			if (stricmp(argv[i], "all")) {
				printf("WARNING: cleaning a specific gdf file is deprecated\n");
			}
		} else if (!stricmp(argv[i], "-cachefilepath")) {
			if (++i >= argc) return false;
			g_cacheFilePath = argv[i];
		} else if (!stricmp(argv[i], "-cachesqlserver")) {
			if (++i >= argc) return false;
			g_cacheSqlServer = argv[i];
		} else if (!stricmp(argv[i], "-cachesqldb")) {
			if (++i >= argc) {
				fprintf(stderr, "No string argument after -cachesqldb!\n\n");
				return false;
			}
			g_cacheSqlDb = argv[i];
		} else if (!stricmp(argv[i], "-nocachedownload")) {
			g_serverCacheUse = false;
		} else if (!stricmp(argv[i], "-cachedownload")) {
			fprintf(stderr, "\n*** WARNING! -cachedownload parameter is deprecated\n*** (cache is on by default.)\n*** Please fix your shortcut/batchfile/cmd/whatever.\n\n");
		} else if (!stricmp(argv[i], "-cacheupload")) {
			if (++i >= argc || strcmp(argv[i], "dontdothis")) {
				fprintf(stderr, "Bad or no -cacheupload password!\n\n");
				return false;
			}
			g_serverCacheUse = true;
			g_serverCacheUpload = true;
		} else if (!stricmp(argv[i], "-cacheprefix")) {
			if (++i >= argc) {
				fprintf(stderr, "No string argument after -cacheprefix!\n\n");
				return false;
			}
			if (argv[i][0] != '/' || argv[i][1] != '/') {
				fprintf(stderr, "Unacceptable -cacheprefix (must begin with \"//\"!)\n\n");
				return false;
			}
			g_cacheAcceptablePrefix = argv[i];
		} else if (!stricmp(argv[i], "-nopause")) {
			g_bPause = false;
		} else if (!stricmp(argv[i], "-y")) {
			g_neverAbort = true;
		} else if (!stricmp(argv[i], "-n")) {
			g_alwaysAbort = true;
		} else if (!stricmp(argv[i], "-skiptype")) {
			if (++i >= argc) return false;
			g_skipGdfNames.insert(std::string(argv[i]) + ".gdf");
		} else if (!stricmp(argv[i], "-single")) {
			if (++i >= argc) return false;
			singleGdfName = std::string(argv[i]) + ".gdf";
			if (++i >= argc) return false;
			if (g_singleConvertData.find(singleGdfName) == g_singleConvertData.end()) {
				g_singleConvertData[singleGdfName] = new std::set<std::string>();
			}
			g_singleConvertData[singleGdfName]->insert(argv[i]);
		} else if (!stricmp(argv[i], "-changelist")) {
			ParseChangeList();
		} else if (!stricmp(argv[i], "-zonesoundvars")) {
			if (++i >= argc) return false;
			if (argv[i][0] != ',') {
				g_zoneSoundaliasLoadspecs += ",";
			}
			g_zoneSoundaliasLoadspecs += argv[i];
			i++;
		} else {
			fprintf(stderr, "\n\nERROR! Unknown switch '%s'\n", argv[i]);
			return false;
		}
	}
	return true;
}

static bool ParseCfg() {
	FILE *fp = fopen("converter.cfg", "r");
	if (!fp) {
		fprintf(stderr, "\n\nERROR! No \"converter.cfg\" file found!\nMake sure you are running converter from the appropriate directory.\n\n");
		return false;
	}
	char *argv[256];
	char lineBuf[1024];
	argv[0] = "<ignored>";
	int argc = 1;
	while (fgets(lineBuf, sizeof(lineBuf), fp)) {
		const char *p = lineBuf;
		for (;;) {
			const char *token = COM_ParseExt(&p, 1);
#line 4182
			assert(token);
			if (!token[0]) {
				break;
			}
			argv[argc++] = strdup(token);
			if (argc == 256) {
				fprintf(stderr, "\n\nERROR! Too many arguments in \"converter.cfg\"!\n\n");
				fclose(fp);
				return false;
			}
		}
	}
	fclose(fp);
	argv[argc] = NULL;
	bool ok = ParseParms(argc, argv);
	while (argc > 1) {
		free(argv[--argc]);
	}
	if (!ok) {
		fprintf(stderr, "\n\nERROR in \"converter.cfg\"\n\n");
		return false;
	}
	return true;
}

static AssetZoneMap g_assetZoneMap[33] = {
	{ "",                          ".cfg",            "rawfile,",                ".cfg",    0 },
	{ "aitype/",                   ".gsc",            "rawfile,aitype/",         ".gsc",    0 },
	{ "animscripts/",              ".gsc",            "rawfile,animscripts/",    ".gsc",    0 },
	{ "animtrees/",                ".atr",            "rawfile,animtrees/",      ".atr",    0 },
	{ "character/",                ".gsc",            "rawfile,character/",      ".gsc",    0 },
	{ "codescripts/",              ".gsc",            "rawfile,codescripts/",    ".gsc",    0 },
	{ "common_scripts/",           ".gsc",            "rawfile,common_scripts/", ".gsc",    0 },
	{ "english/localizedstrings/", ".str",            "localize,",               "",        0 },
	{ "fonts/",                    "",                "font,fonts/",             "",        0 },
	{ "fx/maps/",                  "/iw_impacts.csv", "impactfx,",               "",        0 },
	{ "fx/",                       ".efx",            "fx,",                     "",        0 },
	{ "images/",                   ".iwi",            "image,",                  "",        0 },
	{ "lights/",                   "",                "lightdef,",               "",        0 },
	{ "maps/",                     ".gsc",            "rawfile,maps/",           ".gsc",    0 },
	{ "maps/",                     ".csv",            "ui_map,maps/",            ".csv",    0 },
	{ "materials/",                "",                "material,",               "",        0 },
	{ "materials/",                "",                "material,mc/",            "",        0 },
	{ "materials/",                "",                "material,wc/",            "",        0 },
	{ "mptype/",                   ".gsc",            "rawfile,mptype/",         ".gsc",    0 },
	{ "rumble/",                   ".rmb",            "rawfile,rumble/",         ".rmb",    0 },
	{ "rumble/",                   "",                "rawfile,rumble/",         "",        0 },
	{ "shock/",                    ".shock",          "rawfile,shock/",          ".shock",  0 },
	{ "ui",                        ".menu",           "menufile,ui",             ".menu",   0 },
	{ "ui",                        ".txt",            "menufile,ui",             ".txt",    0 },
	{ "weapons/",                  "",                "weapon,",                 "",        0 },
	{ "xanim/",                    "",                "xanim,",                  "",        0 },
	{ "xmodel/",                   "",                "xmodel,",                 "",        0 },
	{ "xmodelalias/",              ".gsc",            "xmodelalias,",            "",        0 },
	{ "video/",                    ".txt",            "rawfile,video/",          ".txt",    0 },
	{ "soundaliases/",             ".csv",            "sound,",                  "",        1 },
	{ "physic/",                   "",                "physpreset,",             "",        0 },
	{ "vision/",                   ".vision",         "rawfile,vision/",         ".vision", 0 },
	{ "radiant/",                  ".txt",            "rawfile,radiant/",        ".txt",    0 }
};

static const char *g_rawDirs[4] = {
	"share/raw/",
	"share/devraw/",
	"xenon/raw/",
	"xenon/devraw/"
};

static void OutputZoneSourceForAsset(FILE *fp, const char *fullFilename) {
	int len = (int)strlen(g_gamedir[ASSET_DIR_PLATFORM].c_str());
	if (!strncmp(fullFilename, g_gamedir[ASSET_DIR_PLATFORM].c_str(), len)) {
		fullFilename += len;
	} else {
		len = (int)strlen(g_gamedir[ASSET_DIR_SHARE].c_str());
		if (!strncmp(fullFilename, g_gamedir[ASSET_DIR_SHARE].c_str(), len)) {
			fullFilename += len;
		} else {
			unsigned int i;
			for (i = 0; i < 4; i++) {
				len = (int)strlen(g_rawDirs[i]);
				if (!strncmp(fullFilename, g_rawDirs[i], len)) {
					fullFilename += len;
					break;
				}
			}
			if (i == 4) {
				return;
			}
		}
	}

	char assetName2[2048];
	for (unsigned int i = 0; i < 33; i++) {
		const AssetZoneMap *entry = &g_assetZoneMap[i];
		int dirLen = (int)strlen(entry->dir);
		if (strncmp(fullFilename, entry->dir, dirLen)) {
			continue;
		}
		if (!entry->dir[0] && strstr(fullFilename, "/")) {
			continue;
		}
		const char *assetFilename = fullFilename + dirLen;
		int nameLen = (int)strlen(assetFilename) - (int)strlen(entry->ext);
		if (nameLen < 0) {
			continue;
		}
		if (strcmp(fullFilename + dirLen + nameLen, entry->ext)) {
			continue;
		}
		if (!entry->ext[0] && strstr(assetFilename, ".")) {
			continue;
		}
		const char *const noZoneSoundVarsWarning =
			"WARNING: A zonefile soundalias entry \"%s\" was marked for \n"
			"         inclusion, but no -zonesoundvars were passed in to converter.\n"
			"         Skipping asset \"%s\".\n";
#line 4347
		assert(strlen( assetFilename ) < sizeof( assetName2 ));
		strcpy(assetName2, assetFilename);
		assetName2[nameLen] = '\0';
		if (entry->flags & 1) {
			if (!g_zoneSoundaliasLoadspecs.length()) {
				printf(noZoneSoundVarsWarning, assetFilename, assetFilename);
				continue;
			}
			strcat(assetName2, g_zoneSoundaliasLoadspecs.c_str());
		}
		fprintf(fp, "%s%s%s\n", entry->prefix, assetName2, entry->suffix);
	}
}

static void OutputZoneSource() {
	std::string path;
	if (g_platform < CONVERTER_PLATFORM_XENON || g_platform > CONVERTER_PLATFORM_PS3) {
		return;
	}
	path = g_baseDir + "/share/zone_source/mychanges.csv";
	FILE *fp = fopen(path.c_str(), "wt");
	if (!fp) {
		printf("ERROR: Could not open %s\n", path.c_str());
		return;
	}
	for (std::set<std::string>::iterator it = g_derivedChangeList.begin(); it != g_derivedChangeList.end(); ++it) {
		OutputZoneSourceForAsset(fp, it->c_str());
	}
	fclose(fp);
}

static void InitCachePath(int dirType) {
	g_baseGameSrcCachePath[dirType] = g_srcCacheDir + g_gamedir[dirType];
	g_baseGameTgtCachePath[dirType] = g_tgtCacheDir + g_gamedir[dirType];
	CreatePath(g_srcCacheDir, g_gamedir[dirType]);
	CreatePath(g_tgtCacheDir, g_gamedir[dirType]);
}

static void GetSemaphoreFileName() {
	char exeName[260];
	GetModuleFileNameA(NULL, exeName, sizeof(exeName));
	exeName[259] = '\0';
	const char *baseName = exeName;
	for (char *p = exeName; *p; p++) {
		if (*p == '\\' || *p == ':') {
			baseName = p + 1;
		} else if (*p == '.') {
			*p = '\0';
		}
	}
	sprintf(sys_processSemaphoreFile, "__%s", baseName);
}

static bool IsConverterProcess(int pid) {
	HANDLE hProc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
	if (!hProc) {
		return false;
	}
	CloseHandle(hProc);
	HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, pid);
	if (hSnap == INVALID_HANDLE_VALUE) {
		return false;
	}
	MODULEENTRY32 me;
	me.dwSize = sizeof(MODULEENTRY32);
	bool found = false;
	if (Module32First(hSnap, &me)) {
		char exeName[260];
		GetModuleFileNameA(NULL, exeName, sizeof(exeName));
		exeName[259] = '\0';
		const char *baseName = exeName;
		for (char *p = exeName; *p; p++) {
			if (*p == '\\' || *p == ':') {
				baseName = p + 1;
			}
		}
		do {
			if (!stricmp(me.szModule, baseName)) {
				found = true;
				break;
			}
		} while (Module32Next(hSnap, &me));
	}
	CloseHandle(hSnap);
	return found;
}

static bool IsConverterRunning() {
#line 4503
	assert(sys_processSemaphoreFile[0]);
	DWORD pid = GetCurrentProcessId();
	DWORD bytes;
	HANDLE hFile = CreateFileA(sys_processSemaphoreFile, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_HIDDEN, NULL);
	if (hFile != INVALID_HANDLE_VALUE) {
		DWORD oldPid;
		if (ReadFile(hFile, &oldPid, 4, &bytes, NULL) && bytes == 4) {
			CloseHandle(hFile);
			if (pid != oldPid && IsConverterProcess(oldPid)) {
				return true;
			}
		} else {
			CloseHandle(hFile);
		}
	}
	hFile = CreateFileA(sys_processSemaphoreFile, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_HIDDEN, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		printf("File '%s' failed to open", sys_processSemaphoreFile);
		exit(1);
	}
	if (!WriteFile(hFile, &pid, 4, &bytes, NULL) || bytes != 4) {
		CloseHandle(hFile);
		printf("File '%s' failed to write", sys_processSemaphoreFile);
		exit(1);
	}
	CloseHandle(hFile);
	return false;
}

int main(int argc, char *argv[]) {
	timeGetTime();
	char *cwd = _getcwd(NULL, 0);
	FindBasePath(cwd, 0);
	free(cwd);
	g_baseChangeListCachePath = g_baseDir + "assetchangelist/";
	SetDefaultParms();
	if (!ParseCfg() || !ParseParms(argc, argv) || !CheckSufficientParms()) {
		CommandLineHelp();
		return 1;
	}
	GetSemaphoreFileName();
	if (IsConverterRunning()) {
		printf("\nERROR: You can't run multiple copies of converter.exe.  Exiting.\n");
		return 1;
	}
	ConsoleColorInit();
	ProfInit();
	atexit(OnExit);
	SetPlatform();
#line 4577
	assert(g_platform != CONVERTER_PLATFORM_NOT_SET);
	if (g_platform == CONVERTER_PLATFORM_XENON) {
		LoadXenonDeleteDirs();
	}
	InitCachePath(ASSET_DIR_PLATFORM);
	InitCachePath(ASSET_DIR_SHARE);
	if (g_processChangeList) {
		InitChangeList();
		CompareChangeList();
	}
	ProfBegin(PROF_CONVERT);
	DoConvert();
	ProfEnd();
	ProfBegin(PROF_CACHE_CONVERT);
	CacheConvert();
	ProfEnd();
	OutputZoneSource();
	ProfShutdown();
	printf("\n");
	if (g_spam) {
		ProfPrint();
	}
	Server_Shutdown();
	Finish();
	DeleteFileA(sys_processSemaphoreFile);
	return 0;
}

/*
 * Reconstructed dead code, not recovered original source. These helpers are
 * never called and the linker discards them, but their presence changes how
 * the compiler treats g_freeEntryHead (its address is taken), which the
 * shipped code generation depends on.
 */
static void Mem_ClearFreeList(MemFreeEntry **head) {
	*head = 0;
}

static void Mem_ResetFreeList() {
	Mem_ClearFreeList(&g_freeEntryHead);
}

static void *newAlloc(unsigned int size) {
	void *result;
	size = (size + 3) & ~3;
	MemFreeEntry *entry = g_freeEntryHead;
	if (entry) {
		g_freeEntryHead = entry->next;
		int diff = entry->size - size;
		if (diff >= 0) {
			result = entry;
			if ((unsigned int)diff >= sizeof(MemFreeEntry)) {
				entry = (MemFreeEntry *)((unsigned char *)entry + size);
				entry->next = g_freeEntryHead;
				entry->size = diff;
				g_freeEntryHead = entry;
			}
		} else {
			entry = 0;
		}
	}
	if (!entry) {
		int memoryPos = g_memoryPos;
		if (memoryPos + size >= sizeof(g_memoryBuf)) {
			return malloc(size);
		}
		result = &g_memoryBuf[memoryPos];
		g_memoryPos = memoryPos + size;
	}
	if (size >= sizeof(MemFreeEntry)) {
		int idx = (g_prevEntryIndex + 1) & 15;
		g_prevEntryIndex = idx;
		g_prevEntry[idx].ptr = result;
		g_prevEntry[idx].size = size;
	}
	return result;
}

void *operator new(size_t size) {
	return newAlloc(size);
}

void operator delete(void *ptr) {
	unsigned int offset = (unsigned char *)ptr - g_memoryBuf;
	if (offset >= sizeof(g_memoryBuf)) {
		free(ptr);
		return;
	}
	for (int i = 0; i < sizeof(g_prevEntry) / sizeof(g_prevEntry[0]); i++) {
		if (g_prevEntry[i].ptr == ptr) {
			if (!ptr) {
				return;
			}
			g_prevEntry[i].ptr = 0;
			if (i == g_prevEntryIndex) {
				g_prevEntryIndex = (g_prevEntryIndex - 1) & 15;
			}
			unsigned int size = g_prevEntry[i].size;
			unsigned char *endPtr = (unsigned char *)ptr + size;
			if (endPtr == &g_memoryBuf[g_memoryPos]) {
				g_memoryPos = offset;
				return;
			}
			if ((unsigned char *)g_freeEntryHead == endPtr) {
				((MemFreeEntry *)ptr)->next = g_freeEntryHead->next;
				((MemFreeEntry *)ptr)->size = g_freeEntryHead->size + size;
			} else {
				((MemFreeEntry *)ptr)->next = g_freeEntryHead;
				((MemFreeEntry *)ptr)->size = size;
			}
			g_freeEntryHead = (MemFreeEntry *)ptr;
			return;
		}
	}
}
