// Copyright 2008-2026 applet <applet@bp.iij4u.or.jp>
// License: EPL-2.0 - https://www.eclipse.org/legal/epl-2.0/

#include "fixscancodemap.h"
#include "misc.h"
#include "windowstool.h"
#include <tchar.h>
#include <tlhelp32.h>
#include <process.h>
#include <shellapi.h>
#include <objbase.h>

#pragma runtime_checks("", off)
static DWORD WINAPI invokeFunc(InjectInfo *info)
{
	BOOL ret;
	HANDLE hToken = NULL;
	HMODULE hAdvapi32;
	DWORD result = 0;

	FpImpersonateLoggedOnUser pImpersonateLoggedOnUser;
	FpRevertToSelf pRevertToSelf;
	FpOpenProcessToken pOpenProcessToken;

	hAdvapi32 = info->pGetModuleHandle(info->advapi32_);

	pImpersonateLoggedOnUser = (FpImpersonateLoggedOnUser)info->pGetProcAddress(hAdvapi32, info->impersonateLoggedOnUser_);
	pRevertToSelf = (FpRevertToSelf)info->pGetProcAddress(hAdvapi32, info->revertToSelf_);
	pOpenProcessToken = (FpOpenProcessToken)info->pGetProcAddress(hAdvapi32, info->openProcessToken_);

	HANDLE hProcess = info->pOpenProcess(PROCESS_QUERY_INFORMATION, FALSE, info->pid_);
	if (hProcess == NULL)
	{
		result = YAMY_ERROR_ON_OPEN_YAMY_PROCESS;
		goto exit;
	}

	ret = pOpenProcessToken(hProcess, TOKEN_QUERY | TOKEN_DUPLICATE, &hToken);
	if (ret == FALSE)
	{
		result = YAMY_ERROR_ON_OPEN_YAMY_TOKEN;
		goto exit;
	}

	ret = pImpersonateLoggedOnUser(hToken);
	if (ret == FALSE)
	{
		result = YAMY_ERROR_ON_IMPERSONATE;
		goto exit;
	}

	if (info->isVistaOrLater_)
	{
		info->pUpdate4(1);
	}
	else
	{
		info->pUpdate8(0, 1);
	}

	ret = pRevertToSelf();
	if (ret == FALSE)
	{
		result = YAMY_ERROR_ON_REVERT_TO_SELF;
		goto exit;
	}

exit:
	if (hToken != NULL)
	{
		info->pCloseHandle(hToken);
	}

	if (hProcess != NULL)
	{
		info->pCloseHandle(hProcess);
	}

	return result;
}
#ifndef _M_ARM64
static int afterFunc(int arg)
{
	// dummy operation
	// if this function empty, optimizer unify this with other empty functions.
	// following code avoid it.
	arg *= 710810; // non-sense operation
	return arg;
}
#endif
#pragma runtime_checks("", restore)

// Size of the machine code of invokeFunc, or 0 if unknown.
static SIZE_T getInvokeFuncSize()
{
#ifdef _M_ARM64
	// The ARM64 compiler does not place afterFunc next to invokeFunc, so take the
	// length from the unwind data.
	DWORD64 imageBase = 0;
	PRUNTIME_FUNCTION entry = RtlLookupFunctionEntry((DWORD64)invokeFunc, &imageBase, NULL);
	if (entry == NULL || imageBase + entry->BeginAddress != (DWORD64)invokeFunc)
		return 0;
	if (entry->Flag != 0) // packed unwind data
		return (SIZE_T)entry->FunctionLength * 4;
	// the low 18 bits of the .xdata record
	return (SIZE_T)(*(const DWORD *)(imageBase + entry->UnwindData) & 0x3ffff) * 4;
#else
	ULONG_PTR invokeFuncAddr = (ULONG_PTR)invokeFunc;
	ULONG_PTR afterFuncAddr = (ULONG_PTR)afterFunc;
	return afterFuncAddr > invokeFuncAddr ? afterFuncAddr - invokeFuncAddr : 0;
#endif
}

const DWORD FixScancodeMap::s_fixEntryNum = 4;
const DWORD FixScancodeMap::s_fixEntry[] = {
	0x003ae03a,
	0x0029e029,
	0x0070e070,
	0x007be07b,
};

int FixScancodeMap::acquirePrivileges()
{
	int ret = 0;
	HANDLE hToken = NULL;

	if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES, &hToken))
	{
		ret = YAMY_ERROR_ON_OPEN_CURRENT_PROCESS;
		goto exit;
	}

	LUID luid;
	if (!LookupPrivilegeValue(NULL, SE_DEBUG_NAME, &luid))
	{
		ret = YAMY_ERROR_ON_LOOKUP_PRIVILEGE;
		goto exit;
	}

	TOKEN_PRIVILEGES tk_priv;
	tk_priv.PrivilegeCount = 1;
	tk_priv.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
	tk_priv.Privileges[0].Luid = luid;

	if (!AdjustTokenPrivileges(hToken, FALSE, &tk_priv, 0, NULL, NULL))
	{
		ret = YAMY_ERROR_ON_ADJUST_PRIVILEGE;
		goto exit;
	}

exit:
	if (hToken != NULL)
	{
		CloseHandle(hToken);
	}
	return ret;
}

DWORD FixScancodeMap::getWinLogonPid()
{
	DWORD pid = 0;
	DWORD mySessionId = 0;

	if (ProcessIdToSessionId(GetCurrentProcessId(), &mySessionId) == FALSE)
	{
		return 0;
	}

	HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (hSnap == INVALID_HANDLE_VALUE)
	{
		return 0;
	}

	PROCESSENTRY32 pe;
	pe.dwSize = sizeof(pe);

	BOOL bResult = Process32First(hSnap, &pe);
	while (bResult)
	{
		if (!_tcsicmp(pe.szExeFile, _T("winlogon.exe")))
		{
			DWORD sessionId;

			if (ProcessIdToSessionId(pe.th32ProcessID, &sessionId) != FALSE)
			{
				if (sessionId == mySessionId)
				{
					pid = pe.th32ProcessID;
					break;
				}
			}
		}
		bResult = Process32Next(hSnap, &pe);
	}

	CloseHandle(hSnap);
	return pid;
}

bool FixScancodeMap::clean(WlInfo wl)
{
	int ret = 0;

	if (wl.m_hThread != NULL)
	{
		DWORD result;

		if (WaitForSingleObject(wl.m_hThread, 5000) == WAIT_TIMEOUT)
		{
			return false;
		}

		GetExitCodeThread(wl.m_hThread, &result);
		CloseHandle(wl.m_hThread);

		if (wl.m_remoteMem != NULL && wl.m_hProcess != NULL)
		{
			VirtualFreeEx(wl.m_hProcess, wl.m_remoteMem, 0, MEM_RELEASE);
		}

		if (wl.m_remoteInfo != NULL && wl.m_hProcess != NULL)
		{
			VirtualFreeEx(wl.m_hProcess, wl.m_remoteInfo, 0, MEM_RELEASE);
		}

		if (wl.m_hProcess != NULL)
		{
			CloseHandle(wl.m_hProcess);
		}
	}

	return true;
}

int FixScancodeMap::injectThread(DWORD dwPID)
{
	int ret = 0;
	BOOL wFlag;
	WlInfo wi;

	wi.m_hProcess = NULL;
	wi.m_remoteMem = NULL;
	wi.m_remoteInfo = NULL;
	wi.m_hThread = NULL;

	SIZE_T memSize = getInvokeFuncSize();

	// Running broken code in winlogon.exe stops Windows, so give up if the size
	// looks wrong (e.g. the functions were reordered, or called through a thunk).
	if (memSize < 128 || memSize > 4096)
	{
		ret = YAMY_ERROR_INVALID_INJECTION_CODE;
		goto exit;
	}

	if ((wi.m_hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, dwPID)) == NULL)
	{
		ret = YAMY_ERROR_ON_OPEN_WINLOGON_PROCESS;
		m_lastError = GetLastError();
		goto exit;
	}

	wi.m_remoteMem = VirtualAllocEx(wi.m_hProcess, NULL, memSize, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
	if (wi.m_remoteMem == NULL)
	{
		ret = YAMY_ERROR_ON_VIRTUALALLOCEX;
		m_lastError = GetLastError();
		goto exit;
	}

	wFlag = WriteProcessMemory(wi.m_hProcess, wi.m_remoteMem, (char *)invokeFunc, memSize, (SIZE_T *)0);
	if (wFlag == FALSE)
	{
		ret = YAMY_ERROR_ON_WRITEPROCESSMEMORY;
		m_lastError = GetLastError();
		goto exit;
	}
	// ARM64 does not keep the instruction cache coherent with the written code
	FlushInstructionCache(wi.m_hProcess, wi.m_remoteMem, memSize);

	wi.m_remoteInfo = VirtualAllocEx(wi.m_hProcess, NULL, sizeof(m_info), MEM_COMMIT, PAGE_READWRITE);
	if (wi.m_remoteInfo == NULL)
	{
		ret = YAMY_ERROR_ON_VIRTUALALLOCEX;
		m_lastError = GetLastError();
		goto exit;
	}

	wFlag = WriteProcessMemory(wi.m_hProcess, wi.m_remoteInfo, (char *)&m_info, sizeof(m_info), (SIZE_T *)0);
	if (wFlag == FALSE)
	{
		ret = YAMY_ERROR_ON_WRITEPROCESSMEMORY;
		m_lastError = GetLastError();
		goto exit;
	}

	wi.m_hThread = CreateRemoteThread(wi.m_hProcess, NULL, 0,
									  (LPTHREAD_START_ROUTINE)wi.m_remoteMem, wi.m_remoteInfo, 0, NULL);
	if (wi.m_hThread == NULL)
	{
		ret = YAMY_ERROR_ON_CREATEREMOTETHREAD;
		m_lastError = GetLastError();
		goto exit;
	}

	if (WaitForSingleObject(wi.m_hThread, 5000) == WAIT_TIMEOUT)
	{
		ret = YAMY_ERROR_TIMEOUT_INJECTION;
		m_wlTrash.push_back(wi);
		goto dirty_exit;
	}
	DWORD result = -1;
	GetExitCodeThread(wi.m_hThread, &result);
	ret = result;
	CloseHandle(wi.m_hThread);
	wi.m_hThread = NULL;

exit:
	if (wi.m_remoteMem != NULL && wi.m_hProcess != NULL)
	{
		VirtualFreeEx(wi.m_hProcess, wi.m_remoteMem, 0, MEM_RELEASE);
		wi.m_remoteMem = NULL;
	}

	if (wi.m_remoteInfo != NULL && wi.m_hProcess != NULL)
	{
		VirtualFreeEx(wi.m_hProcess, wi.m_remoteInfo, 0, MEM_RELEASE);
		wi.m_remoteInfo = NULL;
	}

	if (wi.m_hProcess != NULL)
	{
		CloseHandle(wi.m_hProcess);
		wi.m_hProcess = NULL;
	}

dirty_exit:
	return ret;
}

int FixScancodeMap::inject()
{
	int result;

	m_lastError = 0;
	if (m_errorOnConstruct)
	{
		return m_errorOnConstruct;
	}

	m_wlTrash.erase(remove_if(m_wlTrash.begin(), m_wlTrash.end(), FixScancodeMap::clean), m_wlTrash.end());

	result = injectThread(m_winlogonPid);
	if (result == YAMY_ERROR_TIMEOUT_INJECTION)
	{
		// retry once
		result = injectThread(m_winlogonPid);
		if (result == YAMY_SUCCESS)
		{
			result = YAMY_ERROR_RETRY_INJECTION_SUCCESS;
		}
	}

	return result;
}

#ifdef _M_X64
// ARM64 host only: let the native ARM64 helper do inject()
int FixScancodeMap::runArm64Helper()
{
	m_lastError = 0;

	// This process may be elevated, so run only the helper next to this exe.
	_TCHAR path[GANA_MAX_PATH];
	DWORD len = GetModuleFileName(NULL, path, NUMBER_OF(path));
	if (len == 0 || len >= NUMBER_OF(path))
	{
		m_lastError = GetLastError();
		return YAMY_ERROR_ON_RUN_ARM64_HELPER;
	}
	tstring helper = pathRemoveFileSpec(path) + _T("\\") + ARM64_HELPER_EXE;

	// The helper has uiAccess, so CreateProcess() cannot be used.
	SHELLEXECUTEINFO sei;
	ZeroMemory(&sei, sizeof(sei));
	sei.cbSize = sizeof(sei);
	// NOASYNC: this thread has no message loop
	sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
	sei.lpVerb = _T("open");
	sei.lpFile = helper.c_str();
	sei.lpParameters = ARM64_HELPER_ARG_UPDATE_SCANCODE_MAP;
	sei.nShow = SW_HIDE;

	HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
	BOOL started = ShellExecuteEx(&sei);
	DWORD err = started ? 0 : GetLastError();
	if (SUCCEEDED(hr))
		CoUninitialize();

	if (!started || sei.hProcess == NULL)
	{
		m_lastError = err;
		return YAMY_ERROR_ON_RUN_ARM64_HELPER;
	}

	// inject() takes up to 10 seconds, when it times out twice
	DWORD code = 0;
	DWORD wait = WaitForSingleObject(sei.hProcess, 15000);
	if (wait == WAIT_OBJECT_0)
		GetExitCodeProcess(sei.hProcess, &code);
	CloseHandle(sei.hProcess);

	if (wait != WAIT_OBJECT_0)
		return YAMY_ERROR_TIMEOUT_INJECTION;
	if (!ARM64_HELPER_EXIT_IS_VALID(code))
	{
		m_lastError = code;
		return YAMY_ERROR_ON_RUN_ARM64_HELPER;
	}
	m_lastError = ARM64_HELPER_EXIT_LASTERROR(code);
	return ARM64_HELPER_EXIT_RESULT(code);
}
#endif

int FixScancodeMap::update()
{
	MINIMIZEDMETRICS mm;
	int result = 0;

	if (m_errorOnConstruct)
	{
		result = m_errorOnConstruct;
		goto exit;
	}

	memset(&mm, 0, sizeof(mm));
	mm.cbSize = sizeof(mm);
	SystemParametersInfo(SPI_GETMINIMIZEDMETRICS, sizeof(mm), &mm, 0);

#ifdef _M_X64
	if (isArm64Host())
		result = runArm64Helper();
	else
#endif
		result = inject();

	mm.iArrange = ARW_HIDE;
	SystemParametersInfo(SPI_SETMINIMIZEDMETRICS, sizeof(mm), &mm, 0);

exit:
	return result;
}

int FixScancodeMap::fix()
{
	ScancodeMap *origMap = NULL, *fixMap = NULL;
	DWORD origSize, fixSize;
	bool ret;
	int result = 0;

	m_lastError = 0;

	// save original Scancode Map
	ret = m_pReg->read(_T("Scancode Map"), NULL, &origSize, NULL, 0);
	if (ret)
	{
		origMap = reinterpret_cast<ScancodeMap *>(malloc(origSize));
		if (origMap == NULL)
		{
			result = YAMY_ERROR_NO_MEMORY;
			goto exit;
		}

		ret = m_pReg->read(_T("Scancode Map"), reinterpret_cast<BYTE *>(origMap), &origSize, NULL, 0);
		if (ret == false)
		{
			result = YAMY_ERROR_ON_READ_SCANCODE_MAP;
			goto exit;
		}

		fixSize = origSize;
		fixMap = reinterpret_cast<ScancodeMap *>(malloc(origSize + s_fixEntryNum * sizeof(s_fixEntry[0])));
		if (fixMap == NULL)
		{
			result = YAMY_ERROR_NO_MEMORY;
			goto exit;
		}

		memcpy_s(fixMap, origSize + s_fixEntryNum, origMap, origSize);
	}
	else
	{
		origSize = 0;
		origMap = NULL;

		fixSize = sizeof(ScancodeMap);
		fixMap = reinterpret_cast<ScancodeMap *>(malloc(sizeof(ScancodeMap) + s_fixEntryNum * sizeof(s_fixEntry[0])));
		if (fixMap == NULL)
		{
			result = YAMY_ERROR_NO_MEMORY;
			goto exit;
		}

		fixMap->header1 = 0;
		fixMap->header2 = 0;
		fixMap->count = 1;
		fixMap->entry[0] = 0;
	}

	for (DWORD i = 0; i < s_fixEntryNum; i++)
	{
		//#ifndef NON_OVERWRITE_MODE
		bool skip = false;

		if (origMap)
		{
			for (DWORD j = 0; j < origMap->count; j++)
			{
				if (HIWORD(s_fixEntry[i]) == HIWORD(origMap->entry[j]))
				{
					skip = true;
				}
			}
		}

		if (skip)
		{
			// s_fixEntry[i] found in original Scancode Map, so don't fix it
			continue;
		}
		//#endif

		// add fix entry to fixMap
		fixMap->entry[fixMap->count - 1] = s_fixEntry[i];
		fixMap->entry[fixMap->count] = 0;
		fixMap->count++;
		fixSize += 4;
	}

	ret = m_pReg->write(_T("Scancode Map"), reinterpret_cast<BYTE *>(fixMap), fixSize);
	if (ret == false)
	{
		result = YAMY_ERROR_ON_WRITE_SCANCODE_MAP;
		goto exit;
	}

	result = update();

	if (origMap)
	{
		ret = m_pReg->write(_T("Scancode Map"), reinterpret_cast<BYTE *>(origMap), origSize);
	}
	else
	{
		ret = m_pReg->remove(_T("Scancode Map"));
	}
	if (ret == false)
	{
		result = YAMY_ERROR_ON_WRITE_SCANCODE_MAP;
		goto exit;
	}

exit:
	free(origMap);
	origMap = NULL;

	free(fixMap);
	fixMap = NULL;

	return result;
}

int FixScancodeMap::restore()
{
	return update();
}

int FixScancodeMap::escape(bool i_escape)
{
	if (i_escape)
	{
		SetEvent(m_hFixEvent);
	}
	else
	{
		SetEvent(m_hRestoreEvent);
	}
	return 0;
}

unsigned int WINAPI FixScancodeMap::threadLoop(void *i_this)
{
	int err;
	DWORD ret;
	FixScancodeMap *This = reinterpret_cast<FixScancodeMap *>(i_this);
	HANDLE handles[] = {This->m_hFixEvent, This->m_hRestoreEvent, This->m_hQuitEvent};
	while ((ret = MsgWaitForMultipleObjects(NUMBER_OF(handles), &handles[0],
											FALSE, INFINITE, QS_POSTMESSAGE)) != WAIT_FAILED)
	{
		switch (ret)
		{
		case WAIT_OBJECT_0: // m_hFixEvent
			ResetEvent(This->m_hFixEvent);
			err = This->fix();
			PostMessage(This->m_hwnd, This->m_messageOnFail, err, 1);
			break;
		case WAIT_OBJECT_0 + 1: // m_hRestoreEvent
			ResetEvent(This->m_hRestoreEvent);
			err = This->restore();
			PostMessage(This->m_hwnd, This->m_messageOnFail, err, 0);
			break;
		case WAIT_OBJECT_0 + 2: // m_hQuiteEvent
			ResetEvent(This->m_hQuitEvent);
			// through below
		default:
			return 0;
			break;
		}
	}
	return 1;
}

int FixScancodeMap::init(HWND i_hwnd, UINT i_messageOnFail)
{
	m_hwnd = i_hwnd;
	m_messageOnFail = i_messageOnFail;
	return 0;
}

FixScancodeMap::FixScancodeMap() : m_hwnd(NULL),
								   m_messageOnFail(WM_NULL),
								   m_errorOnConstruct(0),
								   m_lastError(0),
								   m_winlogonPid(0),
								   m_regHKCU(HKEY_CURRENT_USER, _T("Keyboard Layout")),
								   m_regHKLM(HKEY_LOCAL_MACHINE, _T("SYSTEM\\CurrentControlSet\\Control\\Keyboard Layout")),
								   m_pReg(NULL)
{
	HMODULE hMod;

	m_info.pid_ = GetCurrentProcessId();

	memcpy(&m_info.advapi32_, _T("advapi32.dll"), sizeof(m_info.advapi32_));
	memcpy(&m_info.impersonateLoggedOnUser_, "ImpersonateLoggedOnUser", sizeof(m_info.impersonateLoggedOnUser_));
	memcpy(&m_info.revertToSelf_, "RevertToSelf", sizeof(m_info.revertToSelf_));
	memcpy(&m_info.openProcessToken_, "OpenProcessToken", sizeof(m_info.openProcessToken_));

	m_hFixEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
	ASSERT(m_hFixEvent);
	m_hRestoreEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
	ASSERT(m_hRestoreEvent);
	m_hQuitEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
	ASSERT(m_hQuitEvent);

	m_hThread = (HANDLE)_beginthreadex(NULL, 0, threadLoop, this, 0, &m_threadId);

	hMod = GetModuleHandle(_T("user32.dll"));
	if (hMod != NULL)
	{
		m_info.pUpdate4 = (FpUpdatePerUserSystemParameters4)GetProcAddress(hMod, "UpdatePerUserSystemParameters");
		m_info.pUpdate8 = (FpUpdatePerUserSystemParameters8)m_info.pUpdate4;
		if (m_info.pUpdate4 == NULL)
		{
			return;
		}
	}

	hMod = GetModuleHandle(_T("kernel32.dll"));
	if (hMod != NULL)
	{
		m_info.pGetModuleHandle = (FpGetModuleHandleW)GetProcAddress(hMod, "GetModuleHandleW");
		if (m_info.pGetModuleHandle == NULL)
		{
			return;
		}

		m_info.pGetProcAddress = (FpGetProcAddress)GetProcAddress(hMod, "GetProcAddress");
		if (m_info.pGetProcAddress == NULL)
		{
			return;
		}

		m_info.pOpenProcess = (FpOpenProcess)GetProcAddress(hMod, "OpenProcess");
		if (m_info.pOpenProcess == NULL)
		{
			return;
		}

		m_info.pCloseHandle = (FpCloseHandle)GetProcAddress(hMod, "CloseHandle");
		if (m_info.pCloseHandle == NULL)
		{
			return;
		}
	}

	// Windows7 RC not support Scancode Map on HKCU?
	if (checkWindowsVersion(6, 1) == FALSE)
	{
		m_pReg = &m_regHKCU; // Vista or earlier
	}
	else
	{
		m_pReg = &m_regHKLM; // Windows7 or later
	}

	// prototype of UpdatePerUserSystemParameters() differ vista or earlier
	if (checkWindowsVersion(6, 0) == FALSE)
	{
		m_info.isVistaOrLater_ = 0; // before Vista
	}
	else
	{
		m_info.isVistaOrLater_ = 1; // Vista or later
	}

	m_errorOnConstruct = acquirePrivileges();
	if (m_errorOnConstruct)
	{
		goto exit;
	}

	if ((m_winlogonPid = getWinLogonPid()) == 0)
	{
		m_errorOnConstruct = YAMY_ERROR_ON_GET_WINLOGON_PID;
		goto exit;
	}

exit:;
}

FixScancodeMap::~FixScancodeMap()
{
	SetEvent(m_hQuitEvent);
	WaitForSingleObject(m_hThread, INFINITE);
}
