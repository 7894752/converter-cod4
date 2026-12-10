#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <string>
#include <vector>
#include <map>
#include "parser/parser.h"

struct TargetDir {
	std::string dir;
};

struct DefFileEntry {
	std::string gdfFile;
	std::string name;
	std::vector<std::string> dlls;
	std::vector<bool> dllIsAll;
	std::string sourceDir;
	std::string fileExt;
	bool hasFileExt;
	int version;
	std::vector<TargetDir> targetDirs;
};

extern std::string g_baseDir;
extern std::string g_srcCacheDir;
extern std::string g_tgtCacheDir;
extern std::string g_platformNames[];
extern int g_platform;
extern std::map<std::string, DefFileEntry *> g_defByFile;
extern std::map<std::string, DefFileEntry *> g_defByName;

char *NextFileInList(FILE *f, char *buf, int size);
bool RunCommand(const char *command, const char *args);
std::string ConvertToFileFormat(std::string s);
void FindBasePath(const char *exePath, int stripLevels);
std::string MakeRelativePath(std::string base, std::string full);
bool CanWriteFile(const std::string &relPath);
void ParseDefFiles(std::string gdfFile);

#endif
