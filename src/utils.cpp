#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <malloc.h>
#include "utils.h"

extern "C" char *va(const char *format, ...);

int g_platform;
std::map<std::string, DefFileEntry *> g_defByName;
std::map<std::string, DefFileEntry *> g_defByFile;
std::string g_srcCacheDir;
std::string g_tgtCacheDir;
std::string g_platformNames[4] = { "NOT SET", "pc", "xenon", "ps3" };

void StringBufferInit(stringBuffer *buf, char *string, int maxsize) {
	buf->maxsize = maxsize;
	buf->string = string;
	buf->curpos = string;
	*string = 0;
}

void MakeTabs(int indent, stringBuffer *buf) {
#line 44
	assert(buf->maxsize - ( buf->curpos - buf->string ) > indent);
	while (indent) {
		*buf->curpos = '\t';
		buf->curpos++;
		indent--;
	}
	*buf->curpos = 0;
}

static bool CreateProcessWrapper(char *cmdLine, const char *dir) {
	STARTUPINFOA si;
	PROCESS_INFORMATION pi;

	memset(&si, 0, sizeof(si));
	memset(&pi, 0, sizeof(pi));
	si.cb = sizeof(si);
	si.lpTitle = cmdLine;
	if (!CreateProcessA(NULL, cmdLine, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi)) {
		return false;
	}
	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	return true;
}

char *NextFileInList(FILE *f, char *buf, int size) {
	while (fgets(buf, size, f)) {
		buf[size - 1] = 0;
		char *start = buf;
		while (isspace(*start)) {
			start++;
		}
		int len = strlen(start);
		while (len && isspace(start[len - 1])) {
			len--;
		}
		if (len) {
			start[len] = 0;
			return start;
		}
	}
	return NULL;
}

static void BuildCommandArgsAndWorkingDir(char *cmdLine, char *dir, const char *command, const char *ext, const char *args) {
	sprintf(dir, "%sbin\\", g_baseDir.c_str());
	sprintf(cmdLine, "\"%s%s.%s\" %s", dir, command, ext, args ? args : "");
}

bool RunCommand(const char *command, const char *args) {
	char dir[MAX_PATH];
	char exeCmd[MAX_PATH];
	char batCmd[MAX_PATH];

#line 405
	assert(command);
	BuildCommandArgsAndWorkingDir(batCmd, dir, command, "bat", args);
	if (!CreateProcessWrapper(batCmd, dir)) {
		BuildCommandArgsAndWorkingDir(exeCmd, dir, command, "exe", args);
		if (!CreateProcessWrapper(exeCmd, dir)) {
			MessageBoxA(NULL, va("CreateProcess failed for both\n\"%s\"\nand\n\"%s\"\n", batCmd, exeCmd), "Run External Command Error", MB_OK | MB_ICONWARNING);
		}
	}
	return true;
}

std::string ConvertToFileFormat(std::string s) {
	int len = s.length();
	char *buf = (char *)_alloca(len * 2 + 1);
	char *p = buf;

	for (int i = 0; i < len; i++) {
		switch (s[i]) {
		case '\n':
			*p++ = '\\';
			*p++ = 'n';
			break;
		case '\\':
			*p++ = '\\';
			*p++ = '\\';
			break;
		case '\t':
			*p++ = '\\';
			*p++ = 't';
			break;
		case '\r':
			*p++ = '\\';
			*p++ = 'r';
			break;
		case '\"':
			*p++ = '\\';
			*p++ = '\"';
			break;
		default:
			*p++ = s[i];
			break;
		}
	}
	*p = 0;
	return buf;
}

void FindBasePath(const char *exePath, int stripLevels) {
	int len = strlen(exePath) + 1;
	char *currDir = (char *)_alloca(len);
	strcpy(currDir, exePath);
#line 281
	assert(currDir);
	while (1) {
		char *p = currDir + strlen(currDir) - 1;
		while (*p != '\\' && *p != '/') {
			*p = 0;
			p--;
		}
		if (!stripLevels) {
			break;
		}
		stripLevels--;
		*p = 0;
	}
	g_baseDir = std::string(currDir);
	g_srcCacheDir = g_baseDir + "assetsrccache" + "/";
	g_tgtCacheDir = g_baseDir + "assettgtcache" + "/";
}

std::string MakeRelativePath(std::string base, std::string full) {
	int base_len = base.length();
	int full_len = full.length();
	int base_pos = 0;
	int full_pos = 0;

	while (1) {
		char base_char = base[base_pos];
		if (base_char == '\\' || base_char == '/') {
			do {
				base_pos++;
				if (base_pos >= base_len) {
					break;
				}
				base_char = base[base_pos];
			} while (base_char == '\\' || base_char == '/');
			if (full_pos >= full_len) {
				return "";
			}
			char full_char = full[full_pos];
			if (full_char != '\\' && full_char != '/') {
				return "";
			}
			do {
				full_pos++;
				if (full_pos >= full_len) {
					return "";
				}
				full_char = full[full_pos];
			} while (full_char == '\\' || full_char == '/');
		}
		if (base_pos >= base_len) {
			break;
		}
#line 355
		assert(!(base_char == '\\' || base_char == '/'));
		if (full_pos >= full_len) {
			return "";
		}
		if (strnicmp(&base[base_pos], &full[full_pos], 1)) {
			return "";
		}
		base_pos++;
		full_pos++;
	}
#line 367
	assert(full_pos <= full_len);
	return &full[full_pos];
}

bool CanWriteFile(const std::string &relPath) {
	std::string path;
	path = g_baseDir + relPath;
	FILE *f = fopen(path.c_str(), "wb");
	if (!f) {
		return false;
	}
	fclose(f);
	return true;
}

void ParseDefFiles(std::string gdfFile) {
	std::string token;
	std::string filename;
	std::string name;
	std::string platform;
	std::string dll;
	std::vector<std::string> dlls;
	std::vector<bool> dllIsAll;
	std::string sourceDir;
	std::vector<TargetDir> targetDirs;
	TargetDir targetDir;
	std::string fileExt;
	std::string defDir;

	defDir = g_baseDir + "deffiles" + "/";
	filename = defDir + gdfFile;
	FILE *f = fopen(filename.c_str(), "rb");
	if (!f) {
		return;
	}
	fseek(f, 0, SEEK_END);
	int size = ftell(f);
	if (size <= 0) {
		fclose(f);
		return;
	}
	fseek(f, 0, SEEK_SET);
	char *buf = (char *)malloc(size + 1);
	const char *p = buf;
	if (fread(buf, 1, size, f) != size) {
		printf("ERROR: Short read in ParseDefFiles\n");
		fclose(f);
		return;
	}
	fclose(f);
	buf[size] = 0;

	bool hasFileExt = false;
	int version = 0;
	for (;;) {
		token = COM_Parse(&p);
		if (token == "#name") {
			name = COM_Parse(&p);
			continue;
		}
		if (token == "#dll") {
			platform = COM_Parse(&p);
			dll = COM_Parse(&p);
			if (g_platform != 0) {
				if (platform == g_platformNames[g_platform]) {
					dlls.push_back(dll);
					dllIsAll.push_back(false);
				} else if (platform == "all") {
					dlls.push_back(dll);
					dllIsAll.push_back(true);
				}
			}
			continue;
		}
		if (token == "#source_dir") {
			sourceDir = COM_Parse(&p);
			continue;
		}
		if (token == "#target_dir") {
			targetDir.dir = COM_Parse(&p);
			targetDirs.push_back(targetDir);
			continue;
		}
		if (token == "#file_ext") {
			fileExt = COM_Parse(&p);
			hasFileExt = true;
			continue;
		}
		if (token == "#version") {
			version = atoi(COM_Parse(&p));
			continue;
		}
		COM_RestoreParseSession(&p);
		break;
	}
	free(buf);

	if (name == "" || !targetDirs.size()) {
		return;
	}
	DefFileEntry *entry = new DefFileEntry();
	g_defByName[name] = entry;
	g_defByFile[gdfFile] = entry;
	entry->gdfFile = gdfFile;
	entry->name = name;
	entry->dlls = dlls;
	entry->dllIsAll = dllIsAll;
	entry->sourceDir = sourceDir;
	entry->targetDirs = targetDirs;
	entry->fileExt = fileExt;
	entry->hasFileExt = hasFileExt;
	entry->version = version;
}
