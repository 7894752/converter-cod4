#include <windows.h>
#include <imagehlp.h>
#include <stdio.h>
#include <string.h>
#include "assertive.h"

typedef BOOL (WINAPI *SymGetModuleInfoFunc)(HANDLE hProcess, DWORD dwAddr, PIMAGEHLP_MODULE ModuleInfo);
typedef BOOL (WINAPI *SymGetSymFromAddrFunc)(HANDLE hProcess, DWORD dwAddr, PDWORD pdwDisplacement, PIMAGEHLP_SYMBOL Symbol);
typedef BOOL (WINAPI *SymGetLineFromAddrFunc)(HANDLE hProcess, DWORD dwAddr, PDWORD pdwDisplacement, PIMAGEHLP_LINE Line);
typedef DWORD (WINAPI *SymLoadModuleFunc)(HANDLE hProcess, HANDLE hFile, PSTR ImageName, PSTR ModuleName, DWORD BaseOfDll, DWORD SizeOfDll);
typedef DWORD (WINAPI *SymGetOptionsFunc)(VOID);
typedef DWORD (WINAPI *SymSetOptionsFunc)(DWORD SymOptions);
typedef BOOL (WINAPI *SymInitializeFunc)(HANDLE hProcess, PSTR UserSearchPath, BOOL fInvadeProcess);
typedef PVOID (WINAPI *SymFunctionTableAccessFunc)(HANDLE hProcess, DWORD AddrBase);
typedef BOOL (WINAPI *StackWalkFunc)(DWORD MachineType, HANDLE hProcess, HANDLE hThread, LPSTACKFRAME StackFrame, PVOID ContextRecord, PREAD_PROCESS_MEMORY_ROUTINE ReadMemoryRoutine, PFUNCTION_TABLE_ACCESS_ROUTINE FunctionTableAccessRoutine, PGET_MODULE_BASE_ROUTINE GetModuleBaseRoutine, PTRANSLATE_ADDRESS_ROUTINE TranslateAddress);

static SymGetModuleInfoFunc pSymGetModuleInfo = NULL;
static SymGetSymFromAddrFunc pSymGetSymFromAddr = NULL;
static SymGetLineFromAddrFunc pSymGetLineFromAddr = NULL;
static SymLoadModuleFunc pSymLoadModule = NULL;
static SymGetOptionsFunc pSymGetOptions = NULL;
static SymSetOptionsFunc pSymSetOptions = NULL;
static SymInitializeFunc pSymInitialize = NULL;
static SymFunctionTableAccessFunc pSymFunctionTableAccess = NULL;
unsigned char assertive_fpustate[32];
StackWalkFunc pStackWalk;

static int InfoForPcAddress(HANDLE process, DWORD address, char *msg) {
	int len;
	IMAGEHLP_MODULE moduleInfo;
	struct {
		IMAGEHLP_SYMBOL sym;
		char name[280];
	} symBuf;
	DWORD symDisp;
	IMAGEHLP_LINE lineInfo;

	len = sprintf(msg, "0x%08x:\t", address);
	memset(&moduleInfo, 0, sizeof(moduleInfo));
	moduleInfo.SizeOfStruct = sizeof(moduleInfo);
	if (!pSymGetModuleInfo(process, address, &moduleInfo)) {
		strcpy(msg + len, "name unavailable - SymGetModuleInfo() failed\n");
		return strlen(msg);
	}

	memset(&symBuf, 0, sizeof(symBuf));
	symBuf.sym.SizeOfStruct = sizeof(IMAGEHLP_SYMBOL);
	symBuf.sym.MaxNameLength = 260;
	if (!pSymGetSymFromAddr(process, address, &symDisp, &symBuf.sym)) {
		strcpy(msg + len, "name unavailable - SymGetSymFromAddr() failed\n");
		return strlen(msg);
	}

	memset(&lineInfo, 0, sizeof(lineInfo));
	lineInfo.SizeOfStruct = sizeof(lineInfo);
	if (pSymGetLineFromAddr(process, address, &symDisp, &lineInfo)) {
		len += sprintf(msg + len, "%s\n\t\tin %s (%i)\n", symBuf.sym.Name, lineInfo.FileName, lineInfo.LineNumber);
	} else {
		len += sprintf(msg + len, "%s\n", symBuf.sym.Name);
	}
	return len;
}

static DWORD WINAPI GetModuleBase(HANDLE hProcess, DWORD dwReturnAddress) {
	IMAGEHLP_MODULE moduleInfo;
	MEMORY_BASIC_INFORMATION mbi;
	char filename[MAX_PATH];

	if (pSymGetModuleInfo(hProcess, dwReturnAddress, &moduleInfo)) {
		return moduleInfo.BaseOfImage;
	}
	if (VirtualQueryEx(hProcess, (LPCVOID)dwReturnAddress, &mbi, sizeof(mbi))) {
		if (GetModuleFileNameA((HINSTANCE)mbi.AllocationBase, filename, sizeof(filename))) {
			HANDLE hFile = CreateFileA(filename, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
			return pSymLoadModule(hProcess, hFile, filename, NULL, (DWORD)mbi.AllocationBase, 0);
		}
	}
	return 0;
}

static int StackTrace(char *msg, int depth, int skipCount) {
	static int bSymInit = 0;
	HANDLE hProcess = GetCurrentProcess();
	HANDLE hThread = GetCurrentThread();
	STACKFRAME frame;
	CONTEXT context;
	int i;
	int len;

	if (!bSymInit) {
		HMODULE hMod = LoadLibraryA("IMAGEHLP.DLL");
		DWORD opts;
		if (!hMod) {
			bSymInit = -1;
			return 0;
		}
		pSymGetModuleInfo = (SymGetModuleInfoFunc)GetProcAddress(hMod, "SymGetModuleInfo");
		pSymGetSymFromAddr = (SymGetSymFromAddrFunc)GetProcAddress(hMod, "SymGetSymFromAddr");
		pSymGetLineFromAddr = (SymGetLineFromAddrFunc)GetProcAddress(hMod, "SymGetLineFromAddr");
		pSymLoadModule = (SymLoadModuleFunc)GetProcAddress(hMod, "SymLoadModule");
		pSymGetOptions = (SymGetOptionsFunc)GetProcAddress(hMod, "SymGetOptions");
		pSymSetOptions = (SymSetOptionsFunc)GetProcAddress(hMod, "SymSetOptions");
		pSymInitialize = (SymInitializeFunc)GetProcAddress(hMod, "SymInitialize");
		pSymFunctionTableAccess = (SymFunctionTableAccessFunc)GetProcAddress(hMod, "SymFunctionTableAccess");
		pStackWalk = (StackWalkFunc)GetProcAddress(hMod, "StackWalk");
		if (!pSymGetModuleInfo || !pSymGetSymFromAddr || !pSymGetLineFromAddr || !pSymLoadModule ||
			!pSymGetOptions || !pSymSetOptions || !pSymInitialize || !pSymFunctionTableAccess || !pStackWalk) {
			bSymInit = -1;
			return 0;
		}
		opts = pSymGetOptions();
		opts |= SYMOPT_UNDNAME | SYMOPT_LOAD_LINES;
		pSymSetOptions(opts);
		if (!pSymInitialize(hProcess, NULL, FALSE)) {
			bSymInit = -1;
			strcpy(msg, "failed, SymInitialize() == 0\n");
			return strlen(msg);
		}
		bSymInit = 1;
	} else if (bSymInit < 0) {
		return 0;
	}

	len = 0;
	context.ContextFlags = CONTEXT_FULL;
	if (GetThreadContext(hThread, &context)) {
		memset(&frame, 0, sizeof(frame));
		frame.AddrPC.Mode = AddrModeFlat;
		frame.AddrPC.Offset = context.Eip;
		frame.AddrStack.Mode = AddrModeFlat;
		frame.AddrStack.Offset = context.Esp;
		frame.AddrFrame.Mode = AddrModeFlat;
		frame.AddrFrame.Offset = context.Ebp;

		for (i = 0; i < depth + skipCount; i++) {
			if (pStackWalk(IMAGE_FILE_MACHINE_I386, hProcess, hThread, &frame, &context, NULL, pSymFunctionTableAccess, GetModuleBase, NULL)) {
				if (frame.AddrPC.Offset) {
					if (i >= skipCount) {
						len += InfoForPcAddress(hProcess, frame.AddrPC.Offset, msg + len);
					}
				}
			} else {
				break;
			}
		}
	}
	return len;
}

void Reminder(const char *msg) {
	ChangeDisplaySettingsA(NULL, 0);
	MessageBoxA(NULL, msg, "*** IMPORTANT REMINDER ***", MB_OK | MB_ICONINFORMATION | MB_TASKMODAL | MB_SETFOREGROUND);
}

int MyAssertHandler(const char *exp, const char *filename, int line, int type) {
	DWORD err;
	char errMsg[256];
	char moduleName[MAX_PATH];
	char msg[32768];
	int len;
	int result;

	err = GetLastError();
	FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, err, 0, errMsg, sizeof(errMsg), NULL);
	if (!GetModuleFileNameA(NULL, moduleName, sizeof(moduleName))) {
		strcpy(moduleName, "<unknown>");
	}
	len = sprintf(msg,
		"Expression:\n\t%s\n\nModule:\t%s\nFile:\t%s\nLine:\t%d\nGetLastError(0x%08x): %s\nPartial stack trace:\n",
		exp, moduleName, filename, line, err, errMsg);
	len += StackTrace(msg + len, 10, 2);
	strcpy(msg + len, "\nPress RETRY to debug\n");
	result = MessageBoxA(NULL, msg, type ? "Debug Notification" : "Debug Assertion Failed!",
		MB_ABORTRETRYIGNORE | MB_ICONHAND | MB_DEFBUTTON2 | MB_TASKMODAL | MB_SETFOREGROUND);
	switch (result) {
	case IDABORT:
		ChangeDisplaySettingsA(NULL, 0);
		ExitProcess(-1);
	case IDIGNORE:
		return GetKeyState(VK_SHIFT) ? -1 : 0;
	default:
		return 1;
	}
}
