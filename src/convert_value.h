#ifndef CONVERT_VALUE_H
#define CONVERT_VALUE_H

enum Platform {
	PLATFORM_PC = 0,
	PLATFORM_XENON = 1,
	PLATFORM_PS3 = 2,
	PLATFORM_COUNT = 3
};

class ConvertValue {
public:
	int version;

	virtual const char *GetName() = 0;
	virtual int GetVerbose() = 0;
	virtual const char *GetSourceDirectory() = 0;
	virtual const char *GetTargetDirectory(unsigned index) = 0;
	virtual const char *GetRelativeTargetDirectory(unsigned index) = 0;
	virtual const char *GetSourceRootDirectory() = 0;
	virtual const char *GetTargetRootDirectory() = 0;
	virtual const char *GetTargetPlatformRootDirectory() = 0;
	virtual const char *GetTargetSharedRootDirectory() = 0;
	virtual const char *GetNextKey(const char *key) = 0;
	virtual ConvertValue *GetValue(const char *key) = 0;
	virtual bool IsPrimType() = 0;
	virtual const char *GetString() = 0;
	virtual int GetInteger() = 0;
	virtual float GetFloat() = 0;
	virtual void AddTargetFile(const char *path) = 0;
	virtual void AddUnchangedTargetFile(const char *path) = 0;
	virtual void AddSourceFile(const char *path) = 0;
	virtual void AddSourceAsset(const char *dir, const char *name, const char *extension) = 0;
	virtual int GetPrimType() = 0;
	virtual void AddDebugFile(const char *path) = 0;
	virtual Platform GetPlatform() = 0;
	virtual const char *GetPlatformName() = 0;
};

#endif
