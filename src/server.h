#ifndef SERVER_H
#define SERVER_H

#include <string>
#include "convert_value.h"

extern std::string g_cacheSqlServer;
extern std::string g_cacheSqlDb;
extern std::string g_cacheFilePath;
extern std::string g_cacheAcceptablePrefix;

void Server_Shutdown();
bool Server_SelectAsset(ConvertValue *import, int gdfVersion, int crcKey);
bool Server_FetchCachedAsset();
bool Server_StartCachingAsset();
bool Server_AddSourceToAsset(const char *filename);
bool Server_AddTargetToAsset(const char *filename);
bool Server_FinishCachingAsset();

#endif
