#ifndef XBOXINPUT_XENON_FORGE_COMPAT_H
#define XBOXINPUT_XENON_FORGE_COMPAT_H

// Compatibility layer allowing XboxInput to compile with landaire/xenon-forge
// (LLVM/Clang + xex-link via Buck2) natively on macOS, Linux, and Windows
// without requiring Wine or the proprietary Microsoft Xbox 360 XDK.
//
// Activated only when XBOXINPUT_XENON_FORGE is defined; Visual Studio 2010 /
// XDK builds continue using <xtl.h> and <xkelib.h> unchanged.

// Hide kernel/XAM declarations that source/main.cpp resolves dynamically via
// XexGetProcedureAddress and holds in global function/detour pointers with
// the same names (matching XDK/xkelib where these symbols are not declared).
#define UsbdGetDeviceDescriptor        __xf_unused_UsbdGetDeviceDescriptor
#define UsbdGetInterfaceDescriptor     __xf_unused_UsbdGetInterfaceDescriptor
#define UsbdGetEndpointDescriptor      __xf_unused_UsbdGetEndpointDescriptor
#define UsbdAddDeviceComplete          __xf_unused_UsbdAddDeviceComplete
#define UsbdOpenDefaultEndpoint        __xf_unused_UsbdOpenDefaultEndpoint
#define UsbdOpenEndpoint               __xf_unused_UsbdOpenEndpoint
#define UsbdGetDeviceSpeed             __xf_unused_UsbdGetDeviceSpeed
#define UsbdQueueAsyncTransfer         __xf_unused_UsbdQueueAsyncTransfer
#define UsbdQueueCloseEndpoint         __xf_unused_UsbdQueueCloseEndpoint
#define UsbdQueueCloseDefaultEndpoint  __xf_unused_UsbdQueueCloseDefaultEndpoint
#define UsbdRemoveDeviceComplete       __xf_unused_UsbdRemoveDeviceComplete
#define UsbdPowerDownNotification      __xf_unused_UsbdPowerDownNotification
#define UsbdDriverEntry                __xf_unused_UsbdDriverEntry
#define MmFreePhysicalMemory           __xf_unused_MmFreePhysicalMemory
#define XamUserBindDeviceCallback      __xf_unused_XamUserBindDeviceCallback
#define XamIsSysUiInvokedByXenonButton __xf_unused_XamIsSysUiInvokedByXenonButton
#define XamInputSetState               __xf_unused_XamInputSetState
#define XamInputGetCapabilitiesEx      __xf_unused_XamInputGetCapabilitiesEx

#include <xbox360/xboxkrnl.h>
#include <xbox360/xam.h>

#undef UsbdGetDeviceDescriptor
#undef UsbdGetInterfaceDescriptor
#undef UsbdGetEndpointDescriptor
#undef UsbdAddDeviceComplete
#undef UsbdOpenDefaultEndpoint
#undef UsbdOpenEndpoint
#undef UsbdGetDeviceSpeed
#undef UsbdQueueAsyncTransfer
#undef UsbdQueueCloseEndpoint
#undef UsbdQueueCloseDefaultEndpoint
#undef UsbdRemoveDeviceComplete
#undef UsbdPowerDownNotification
#undef UsbdDriverEntry
#undef MmFreePhysicalMemory
#undef XamUserBindDeviceCallback
#undef XamIsSysUiInvokedByXenonButton
#undef XamInputSetState
#undef XamInputGetCapabilitiesEx
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// ---- MSVC / XDK annotation and calling-convention compatibility -------------
#ifndef _In_
#define _In_
#endif
#ifndef _Out_
#define _Out_
#endif
#ifndef _Inout_
#define _Inout_
#endif
#ifndef APIENTRY
#define APIENTRY
#endif
#ifndef WINAPI
#define WINAPI
#endif
#ifndef __stdcall
#define __stdcall
#endif
#ifndef __int8
#define __int8 char
#endif
#ifndef UNREFERENCED_PARAMETER
#define UNREFERENCED_PARAMETER(x) ((void)(x))
#endif
#ifndef ARRAYSIZE
#define ARRAYSIZE(a) (sizeof(a) / sizeof((a)[0]))
#endif
#ifndef MAX_PATH
#define MAX_PATH 260
#endif

typedef uint32_t UINT32;
typedef int32_t  INT32;
typedef int16_t  INT16;
typedef LONG     HRESULT;

typedef DWORD (*LPTHREAD_START_ROUTINE)(PVOID);

// ---- Status / Win32 error codes --------------------------------------------
#ifndef STATUS_SUCCESS
#define STATUS_SUCCESS ((NTSTATUS)0x00000000L)
#endif
#ifndef NT_ERROR
#define NT_ERROR(Status) (((ULONG)(Status)) >> 30 == 3)
#endif
#ifndef ERROR_SUCCESS
#define ERROR_SUCCESS 0L
#endif
#ifndef ERROR_INVALID_PARAMETER
#define ERROR_INVALID_PARAMETER 87L
#endif
#ifndef ERROR_DEVICE_NOT_CONNECTED
#define ERROR_DEVICE_NOT_CONNECTED 1167L
#endif

// ---- Process / object / thread constants -----------------------------------
#ifndef PROC_USER
#define PROC_USER 1
#endif
#ifndef PROC_SYSTEM
#define PROC_SYSTEM 2
#endif
#ifndef OBJ_SYS_STRING
#define OBJ_SYS_STRING "\\System??\\%s"
#endif
#ifndef OBJ_USR_STRING
#define OBJ_USR_STRING "\\??\\%s"
#endif
#ifndef THREAD_PRIORITY_NORMAL
#define THREAD_PRIORITY_NORMAL 0
#endif

// ---- XAM notification & input constants ------------------------------------
#ifndef XUSER_INDEX_ANY
#define XUSER_INDEX_ANY 0x000000FFu
#endif
#ifndef XN_SYS_INPUTDEVICESCHANGED
#define XN_SYS_INPUTDEVICESCHANGED 0x00000009u
#endif

typedef enum _XNOTIFYQUEUEUI_TYPE {
	XNOTIFYUI_TYPE_FRIENDONLINE = 0,
	XNOTIFYUI_TYPE_GENERIC = 3,
	XNOTIFYUI_TYPE_PREFERRED_REVIEW = 14,
	XNOTIFYUI_TYPE_REMOVEDGAMEPAD = 19,
	XNOTIFYUI_TYPE_CANCELPERSISTENT = 23,
	XNOTIFYUI_TYPE_CONSOLEMESSAGE = 34,
} XNOTIFYQUEUEUI_TYPE;

typedef enum _XNOTIFYUI_PRIORITY {
	XNOTIFYUI_PRIORITY_LOW = 0,
	XNOTIFYUI_PRIORITY_DEFAULT = 1,
	XNOTIFYUI_PRIORITY_HIGH = 2,
	XNOTIFYUI_PRIORITY_PERSISTENT = 3,
} XNOTIFYUI_PRIORITY;

// ---- XEX execution ID compatibility ----------------------------------------
#ifndef XEX_HEADER_EXECUTION_ID
#define XEX_HEADER_EXECUTION_ID XEX_HEADER_EXECUTION_INFO
#endif

typedef struct _XEX_EXECUTION_ID {
	ULONG MediaID;
	ULONG Version;
	ULONG BaseVersion;
	ULONG TitleID;
	UCHAR Platform;
	UCHAR ExecutableType;
	UCHAR DiscNum;
	UCHAR DiscTotal;
	ULONG SaveGameID;
} XEX_EXECUTION_ID, *PXEX_EXECUTION_ID;

// ---- PowerPC intrinsics and atomics ----------------------------------------
static inline void __sync(void) {
	__asm__ volatile("sync" ::: "memory");
}

static inline void __isync(void) {
	__asm__ volatile("isync" ::: "memory");
}

static inline void __dcbst(int offset, const void* addr) {
	const BYTE* p = (const BYTE*)addr + offset;
	__asm__ volatile("dcbst 0, %0" :: "r"(p) : "memory");
}

static inline void MemoryBarrier(void) {
	__sync();
}

#define doSync(addr) do { __dcbst(0, (addr)); __sync(); __isync(); } while (0)

static inline LONG InterlockedExchange(volatile LONG* target, LONG value) {
	return __atomic_exchange_n(target, value, __ATOMIC_SEQ_CST);
}

static inline LONG InterlockedCompareExchange(volatile LONG* target,
	LONG exchange, LONG comparand) {
	LONG expected = comparand;
	__atomic_compare_exchange_n(target, &expected, exchange, false,
		__ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
	return expected;
}

static inline LONG InterlockedIncrement(volatile LONG* target) {
	return __atomic_add_fetch(target, 1, __ATOMIC_SEQ_CST);
}

static inline PVOID InterlockedExchangePointer(PVOID volatile* target, PVOID value) {
	return __atomic_exchange_n(target, value, __ATOMIC_SEQ_CST);
}

// ---- Kernel / XAPI runtime helpers -----------------------------------------
static inline DWORD GetTickCount(void) {
	return (DWORD)KeTimeStampBundle.TickCount;
}

static inline void Sleep(DWORD milliseconds) {
	LARGE_INTEGER interval;
	interval.QuadPart = milliseconds ? -((LONGLONG)milliseconds * 10000LL) : 0LL;
	KeDelayExecutionThread(KernelMode, FALSE, &interval);
}

static inline BOOL CloseHandle(HANDLE handle) {
	return handle ? (NtClose(handle) >= 0) : FALSE;
}

static inline DWORD XSetThreadProcessor(HANDLE handle, DWORD hardwareThread) {
	if (!handle || hardwareThread >= 6)
		return (DWORD)-1;
	PVOID threadObj = nullptr;
	if (ObReferenceObjectByHandle(handle, &ExThreadObjectType, &threadObj) < 0 || !threadObj)
		return (DWORD)-1;
	KAFFINITY prev = 0;
	KeSetAffinityThread((PKTHREAD)threadObj, (KAFFINITY)(1u << hardwareThread), &prev);
	ObDereferenceObject(threadObj);
	return (DWORD)prev;
}

static inline BOOL SetThreadPriority(HANDLE handle, int priority) {
	if (!handle)
		return FALSE;
	PVOID threadObj = nullptr;
	if (ObReferenceObjectByHandle(handle, &ExThreadObjectType, &threadObj) < 0 || !threadObj)
		return FALSE;
	KeSetBasePriorityThread((PKTHREAD)threadObj, (LONG)priority);
	ObDereferenceObject(threadObj);
	return TRUE;
}

static inline HANDLE CreateThread(PVOID, SIZE_T stackSize,
	LPTHREAD_START_ROUTINE startAddress, PVOID parameter,
	DWORD creationFlags, PDWORD threadId) {
	HANDLE handle = nullptr;
	HANDLE tid = nullptr;
	NTSTATUS st = ExCreateThread(&handle, stackSize, &tid, nullptr,
		(PKSTART_ROUTINE)startAddress, parameter, creationFlags);
	if (st < 0 || !handle)
		return nullptr;
	if (threadId)
		*threadId = (DWORD)(ULONG_PTR)tid;
	return handle;
}

static inline HANDLE GetModuleHandleA(const char* name) {
	if (!name)
		return nullptr;
	PLDR_DATA_TABLE_ENTRY mod = nullptr;
	if (XexGetModuleHandle(name, &mod) < 0)
		return nullptr;
	return (HANDLE)mod;
}

static inline DWORD XInputGetState(DWORD userIndex, PXINPUT_STATE state) {
	return XamInputGetState(userIndex, XINPUT_FLAG_GAMEPAD, state);
}

// C++ overloads so XDK-style XexGetProcedureAddress(HANDLE, ord, &typedFn)
// and L"..." wide-literal XNotifyQueueUI calls compile unchanged.
template <typename T>
static inline NTSTATUS XexGetProcedureAddress(HANDLE moduleHandle,
	ULONG ordinal, T* procedureAddress) {
	PVOID resolved = nullptr;
	NTSTATUS st = ::XexGetProcedureAddress(
		(PLDR_DATA_TABLE_ENTRY)moduleHandle, ordinal, &resolved);
	if (procedureAddress)
		*procedureAddress = (T)resolved;
	return st;
}

static inline LONG XNotifyQueueUI(ULONG type, ULONG userIndex, ULONG priority,
	const wchar_t* text, ULONGLONG data) {
	return ::XNotifyQueueUI(type, userIndex, priority, (PCWSTR)text, data);
}

static inline LONG XNotifyQueueUI(ULONG type, ULONG userIndex, ULONG priority,
	int nullText, ULONGLONG data) {
	(void)nullText;
	return ::XNotifyQueueUI(type, userIndex, priority, (PCWSTR)0, data);
}

// ---- String helpers missing from freestanding libc -------------------------
static inline int _stricmp(const char* a, const char* b) {
	if (!a && !b) return 0;
	if (!a) return -1;
	if (!b) return 1;
	while (*a && *b) {
		unsigned char ca = (unsigned char)*a++;
		unsigned char cb = (unsigned char)*b++;
		if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca + ('a' - 'A'));
		if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb + ('a' - 'A'));
		if (ca != cb) return (int)ca - (int)cb;
	}
	return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

static inline int sprintf_s(char* buffer, size_t size, const char* format, ...) {
	if (!buffer || size == 0 || !format)
		return -1;
	va_list args;
	va_start(args, format);
	int written = vsnprintf(buffer, size, format, args);
	va_end(args);
	return written;
}

// ---- Kernel-backed stdio FILE shim for XboxInput.ini & XboxInputGip.log ----
#ifndef EOF
#define EOF (-1)
#endif
#ifndef SEEK_SET
#define SEEK_SET 0
#endif

struct XboxInputFile {
	HANDLE handle;
	bool appendMode;
	bool errorFlag;
	bool eofFlag;
	LONGLONG position;
};

typedef struct XboxInputFile FILE;

static inline bool XboxInputToNtPath(const char* dosPath, char* ntPath, size_t capacity) {
	if (!dosPath || !dosPath[0] || !ntPath || capacity < 16)
		return false;
	if (dosPath[0] == '\\') {
		size_t len = strlen(dosPath);
		if (len + 1 > capacity)
			return false;
		memcpy(ntPath, dosPath, len + 1);
		return true;
	}
	const char* prefix = (KeGetCurrentProcessType() == PROC_SYSTEM) ? "\\System??\\" : "\\??\\";
	int n = snprintf(ntPath, capacity, "%s%s", prefix, dosPath);
	return n > 0 && (size_t)n < capacity;
}

static inline FILE* fopen(const char* path, const char* mode) {
	if (!path || !mode)
		return nullptr;
	char ntPath[MAX_PATH + 16];
	if (!XboxInputToNtPath(path, ntPath, sizeof(ntPath)))
		return nullptr;

	ACCESS_MASK access = SYNCHRONIZE;
	ULONG disposition = FILE_OPEN;
	bool appendMode = false;
	if (mode[0] == 'r') {
		access |= GENERIC_READ;
		disposition = FILE_OPEN;
	}
	else if (mode[0] == 'w') {
		access |= GENERIC_WRITE;
		disposition = FILE_OVERWRITE_IF;
	}
	else if (mode[0] == 'a') {
		access |= GENERIC_WRITE;
		disposition = FILE_OPEN_IF;
		appendMode = true;
	}
	else {
		return nullptr;
	}

	OBJECT_STRING objName;
	RtlInitAnsiString(&objName, ntPath);
	OBJECT_ATTRIBUTES attrs;
	attrs.RootDirectory = nullptr;
	attrs.ObjectName = &objName;
	attrs.Attributes = OBJ_CASE_INSENSITIVE;

	HANDLE handle = nullptr;
	IO_STATUS_BLOCK iosb;
	memset(&iosb, 0, sizeof(iosb));
	NTSTATUS st = NtCreateFile(&handle, access, &attrs, &iosb, nullptr,
		FILE_ATTRIBUTE_NORMAL, FILE_SHARE_READ | FILE_SHARE_WRITE,
		disposition, FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE);
	if (st < 0 || !handle)
		return nullptr;

	FILE* file = (FILE*)malloc(sizeof(FILE));
	if (!file) {
		NtClose(handle);
		return nullptr;
	}
	file->handle = handle;
	file->appendMode = appendMode;
	file->errorFlag = false;
	file->eofFlag = false;
	file->position = 0;
	return file;
}

static inline int fclose(FILE* file) {
	if (!file)
		return EOF;
	NTSTATUS st = file->handle ? NtClose(file->handle) : STATUS_SUCCESS;
	free(file);
	return st >= 0 ? 0 : EOF;
}

static inline int fflush(FILE* file) {
	if (!file || !file->handle)
		return EOF;
	IO_STATUS_BLOCK iosb;
	memset(&iosb, 0, sizeof(iosb));
	NTSTATUS st = NtFlushBuffersFile(file->handle, &iosb);
	if (st < 0) {
		file->errorFlag = true;
		return EOF;
	}
	return 0;
}

static inline int ferror(FILE* file) {
	return (!file || file->errorFlag) ? 1 : 0;
}

static inline size_t fread(void* buffer, size_t size, size_t count, FILE* file) {
	if (!buffer || !file || !file->handle || size == 0 || count == 0)
		return 0;
	const size_t totalBytes = size * count;
	IO_STATUS_BLOCK iosb;
	memset(&iosb, 0, sizeof(iosb));
	LARGE_INTEGER offset;
	offset.QuadPart = file->position;
	NTSTATUS st = NtReadFile(file->handle, nullptr, nullptr, nullptr, &iosb,
		buffer, (ULONG)totalBytes, &offset);
	if (st < 0) {
		if ((ULONG)st == 0xC0000011u) // STATUS_END_OF_FILE
			file->eofFlag = true;
		else
			file->errorFlag = true;
		return 0;
	}
	const size_t got = (size_t)iosb.Information;
	file->position += (LONGLONG)got;
	if (got < totalBytes)
		file->eofFlag = true;
	return got / size;
}

static inline size_t fwrite(const void* buffer, size_t size, size_t count, FILE* file) {
	if (!buffer || !file || !file->handle || size == 0 || count == 0)
		return 0;
	const size_t totalBytes = size * count;
	IO_STATUS_BLOCK iosb;
	memset(&iosb, 0, sizeof(iosb));
	LARGE_INTEGER offset;
	if (file->appendMode) {
		offset.LowPart = FILE_WRITE_TO_END_OF_FILE;
		offset.HighPart = -1;
	}
	else {
		offset.QuadPart = file->position;
	}
	NTSTATUS st = NtWriteFile(file->handle, nullptr, nullptr, nullptr, &iosb,
		(PVOID)buffer, (ULONG)totalBytes, &offset);
	if (st < 0) {
		file->errorFlag = true;
		return 0;
	}
	const size_t written = (size_t)iosb.Information;
	if (!file->appendMode)
		file->position += (LONGLONG)written;
	return written / size;
}

static inline int fseek(FILE* file, long offset, int origin) {
	if (!file || !file->handle || origin != SEEK_SET || offset < 0)
		return -1;
	FILE_POSITION_INFORMATION pos;
	pos.CurrentByteOffset.QuadPart = (LONGLONG)offset;
	IO_STATUS_BLOCK iosb;
	memset(&iosb, 0, sizeof(iosb));
	NTSTATUS st = NtSetInformationFile(file->handle, &iosb, &pos, sizeof(pos),
		FilePositionInformation);
	if (st < 0) {
		file->errorFlag = true;
		return -1;
	}
	file->position = (LONGLONG)offset;
	file->eofFlag = false;
	return 0;
}

static inline int fgetc(FILE* file) {
	unsigned char ch = 0;
	return fread(&ch, 1, 1, file) == 1 ? (int)ch : EOF;
}

static inline char* fgets(char* out, int size, FILE* file) {
	if (!out || size <= 1 || !file)
		return nullptr;
	int i = 0;
	while (i + 1 < size) {
		int ch = fgetc(file);
		if (ch == EOF)
			break;
		out[i++] = (char)ch;
		if (ch == '\n')
			break;
	}
	if (i == 0)
		return nullptr;
	out[i] = '\0';
	return out;
}

static inline int fputs(const char* text, FILE* file) {
	if (!text || !file)
		return EOF;
	const size_t len = strlen(text);
	if (len == 0)
		return 0;
	return fwrite(text, 1, len, file) == len ? 0 : EOF;
}

static inline int fprintf(FILE* file, const char* format, ...) {
	if (!file || !format)
		return -1;
	char buffer[1024];
	va_list args;
	va_start(args, format);
	int n = vsnprintf(buffer, sizeof(buffer), format, args);
	va_end(args);
	if (n < 0) {
		file->errorFlag = true;
		return -1;
	}
	size_t toWrite = (size_t)n;
	if (toWrite >= sizeof(buffer))
		toWrite = sizeof(buffer) - 1;
	if (toWrite > 0 && fwrite(buffer, 1, toWrite, file) != toWrite)
		return -1;
	return (int)toWrite;
}

static inline int remove(const char* path) {
	char ntPath[MAX_PATH + 16];
	if (!XboxInputToNtPath(path, ntPath, sizeof(ntPath)))
		return -1;
	OBJECT_STRING objName;
	RtlInitAnsiString(&objName, ntPath);
	OBJECT_ATTRIBUTES attrs;
	attrs.RootDirectory = nullptr;
	attrs.ObjectName = &objName;
	attrs.Attributes = OBJ_CASE_INSENSITIVE;

	HANDLE handle = nullptr;
	IO_STATUS_BLOCK iosb;
	memset(&iosb, 0, sizeof(iosb));
	NTSTATUS st = NtCreateFile(&handle, DELETE | SYNCHRONIZE, &attrs, &iosb,
		nullptr, FILE_ATTRIBUTE_NORMAL,
		FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		FILE_OPEN, FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE);
	if (st < 0 || !handle)
		return -1;

	FILE_DISPOSITION_INFORMATION disp;
	disp.DeleteFile = TRUE;
	st = NtSetInformationFile(handle, &iosb, &disp, sizeof(disp),
		FileDispositionInformation);
	NtClose(handle);
	return st >= 0 ? 0 : -1;
}

static inline int rename(const char* oldPath, const char* newPath) {
	char oldNt[MAX_PATH + 16];
	char newNt[MAX_PATH + 16];
	if (!XboxInputToNtPath(oldPath, oldNt, sizeof(oldNt)) ||
		!XboxInputToNtPath(newPath, newNt, sizeof(newNt)))
		return -1;

	OBJECT_STRING objName;
	RtlInitAnsiString(&objName, oldNt);
	OBJECT_ATTRIBUTES attrs;
	attrs.RootDirectory = nullptr;
	attrs.ObjectName = &objName;
	attrs.Attributes = OBJ_CASE_INSENSITIVE;

	HANDLE handle = nullptr;
	IO_STATUS_BLOCK iosb;
	memset(&iosb, 0, sizeof(iosb));
	NTSTATUS st = NtCreateFile(&handle, DELETE | GENERIC_WRITE | SYNCHRONIZE,
		&attrs, &iosb, nullptr, FILE_ATTRIBUTE_NORMAL,
		FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		FILE_OPEN, FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE);
	if (st < 0 || !handle)
		return -1;

	FILE_RENAME_INFORMATION info;
	info.ReplaceIfExists = TRUE;
	info.RootDirectory = nullptr;
	RtlInitAnsiString(&info.FileName, newNt);
	st = NtSetInformationFile(handle, &iosb, &info, sizeof(info),
		FileRenameInformation);
	NtClose(handle);
	return st >= 0 ? 0 : -1;
}

#endif
