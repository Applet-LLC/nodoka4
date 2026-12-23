// Copyright 2008-2026 applet <applet@bp.iij4u.or.jp>
// License: EPL-2.0 - https://www.eclipse.org/legal/epl-2.0/

#include <list>
#include <windows.h>
#include "registry.h"

typedef HMODULE(WINAPI *FpGetModuleHandleW)(LPCWSTR);
typedef FARPROC(WINAPI *FpGetProcAddress)(HMODULE, LPCSTR);
typedef BOOL(WINAPI *FpUpdatePerUserSystemParameters4)(BOOL);
typedef BOOL(WINAPI *FpUpdatePerUserSystemParameters8)(DWORD, BOOL);
typedef HANDLE(WINAPI *FpOpenProcess)(DWORD, BOOL, DWORD);
typedef BOOL(WINAPI *FpOpenProcessToken)(HANDLE, DWORD, PHANDLE);
typedef BOOL(WINAPI *FpImpersonateLoggedOnUser)(HANDLE);
typedef BOOL(WINAPI *FpRevertToSelf)(VOID);
typedef BOOL(WINAPI *FpCloseHandle)(HANDLE);

typedef struct
{
	DWORD isVistaOrLater_;
	DWORD pid_;
	TCHAR advapi32_[64];
	CHAR impersonateLoggedOnUser_[32];
	CHAR revertToSelf_[32];
	CHAR openProcessToken_[32];
	FpGetModuleHandleW pGetModuleHandle;
	FpGetProcAddress pGetProcAddress;
	FpUpdatePerUserSystemParameters4 pUpdate4;
	FpUpdatePerUserSystemParameters8 pUpdate8;
	FpOpenProcess pOpenProcess;
	FpCloseHandle pCloseHandle;
} InjectInfo;

// On an ARM64 host, x64 nodoka cannot create a thread in the ARM64 winlogon.exe
// (issue #39). It runs nodoka_helper_arm64.exe with this argument instead, and
// the helper does only the injection and exits.
#define ARM64_HELPER_EXE _T("nodoka_helper_arm64.exe")
#define ARM64_HELPER_ARG_UPDATE_SCANCODE_MAP _T("-updateScancodeMap")

// Exit code of the helper: marker (4bit), YAMY_ERROR_* (12bit), GetLastError() (16bit).
// The marker tells it from the exit code of a helper that crashed, or that is
// too old to know the argument.
#define ARM64_HELPER_EXIT_MARKER 0x50000000
#define ARM64_HELPER_EXIT_CODE(i_result, i_lastError) \
	(ARM64_HELPER_EXIT_MARKER | (((DWORD)(i_result) & 0xfff) << 16) | ((DWORD)(i_lastError) & 0xffff))
#define ARM64_HELPER_EXIT_IS_VALID(i_code) (((i_code) & 0xf0000000) == ARM64_HELPER_EXIT_MARKER)
#define ARM64_HELPER_EXIT_RESULT(i_code) (((i_code) >> 16) & 0xfff)
#define ARM64_HELPER_EXIT_LASTERROR(i_code) ((i_code) & 0xffff)

class FixScancodeMap
{
private:
	typedef struct
	{
		DWORD header1;
		DWORD header2;
		DWORD count;
		DWORD entry[1];
	} ScancodeMap;

	typedef struct
	{
		HANDLE m_hProcess;
		LPVOID m_remoteMem;
		LPVOID m_remoteInfo;
		HANDLE m_hThread;
	} WlInfo;

private:
	static const DWORD s_fixEntryNum;
	static const DWORD s_fixEntry[];

private:
	HWND m_hwnd;
	UINT m_messageOnFail;
	int m_errorOnConstruct;
	DWORD m_lastError; // GetLastError() of the last failure, only for the log
	DWORD m_winlogonPid;
	std::list<WlInfo> m_wlTrash;
	InjectInfo m_info;
	Registry m_regHKCU;
	Registry m_regHKLM;
	Registry *m_pReg;
	HANDLE m_hFixEvent;
	HANDLE m_hRestoreEvent;
	HANDLE m_hQuitEvent;
	HANDLE m_hThread;
	unsigned m_threadId;

private:
	int acquirePrivileges();
	DWORD getWinLogonPid();
	static bool clean(WlInfo wl);
	int injectThread(DWORD dwPID);
#ifdef _M_X64
	int runArm64Helper();
#endif
	int update();
	int fix();
	int restore();
	static unsigned int WINAPI threadLoop(void *i_this);

public:
	FixScancodeMap();
	~FixScancodeMap();

	int init(HWND i_hwnd, UINT i_messageOnFail);
	int escape(bool i_escape);

	/// make winlogon.exe reload Scancode Map. winlogon.exe must be of the same
	/// architecture as this process.
	int inject();
	DWORD getLastError() const { return m_lastError; }
};
