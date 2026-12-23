//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// windowstool.cpp
// Copyright 2008-2026 applet <applet@bp.iij4u.or.jp>
// License: EPL-2.0 - https://www.eclipse.org/legal/epl-2.0/

#include "misc.h"

#include "windowstool.h"
#include "array.h"

#include <windowsx.h>
#include <malloc.h>
#include <shlwapi.h>
#include <dwmapi.h>
#include <wintrust.h>
#include <softpub.h>
#pragma comment(lib, "wintrust.lib")

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Global variables

// instance handle of this application
HINSTANCE g_hInst = NULL;

// Window Handle of Setting Dialog
HWND m_hwndSetting = NULL;

// Hook DLL status (empty = OK)
tstring g_hookDllStatus;

bool verifyDllSignature(const tstring &path)
{
	// Non-existent file: report as "not OK" so callers know the file can't be trusted.
	// Callers that treat absence as normal should check file existence beforehand.
	WINTRUST_FILE_INFO fi = {};
	fi.cbStruct       = sizeof(fi);
	fi.pcwszFilePath  = path.c_str();
	GUID action = WINTRUST_ACTION_GENERIC_VERIFY_V2;
	WINTRUST_DATA wd  = {};
	wd.cbStruct            = sizeof(wd);
	wd.dwUIChoice          = WTD_UI_NONE;
	wd.fdwRevocationChecks = WTD_REVOKE_NONE;
	wd.dwUnionChoice       = WTD_CHOICE_FILE;
	wd.pFile               = &fi;
	wd.dwStateAction       = WTD_STATEACTION_VERIFY;
	LONG r = WinVerifyTrust(NULL, &action, &wd);
	wd.dwStateAction       = WTD_STATEACTION_CLOSE;
	WinVerifyTrust(NULL, &action, &wd);
	return r == ERROR_SUCCESS;
}

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Functions

// load resource string
tstring loadString(UINT i_id)
{
	_TCHAR buf[1024];
	if (LoadString(g_hInst, i_id, buf, NUMBER_OF(buf)))
		return tstring(buf);
	else
		return _T("");
}

// load small icon resource
HICON loadSmallIcon(UINT i_id)
{
	return reinterpret_cast<HICON>(
		LoadImage(g_hInst, MAKEINTRESOURCE(i_id), IMAGE_ICON, 16, 16, 0));
}

// load big icon resource
HICON loadBigIcon(UINT i_id)
{
	return reinterpret_cast<HICON>(
		LoadImage(g_hInst, MAKEINTRESOURCE(i_id), IMAGE_ICON, 32, 32, 0));
}

// set small icon to the specified window.
// @return handle of previous icon or NULL
HICON setSmallIcon(HWND i_hwnd, UINT i_id)
{
	HICON hicon = (i_id == static_cast<UINT>(-1)) ? NULL : loadSmallIcon(i_id);
	return reinterpret_cast<HICON>(
		SendMessage(i_hwnd, WM_SETICON, static_cast<WPARAM>(ICON_SMALL),
					reinterpret_cast<LPARAM>(hicon)));
}

// set big icon to the specified window.
// @return handle of previous icon or NULL
HICON setBigIcon(HWND i_hwnd, UINT i_id)
{
	HICON hicon = (i_id == static_cast<UINT>(-1)) ? NULL : loadBigIcon(i_id);
	return reinterpret_cast<HICON>(
		SendMessage(i_hwnd, WM_SETICON, static_cast<WPARAM>(ICON_BIG),
					reinterpret_cast<LPARAM>(hicon)));
}

// remove icon from a window that is set by setSmallIcon
void unsetSmallIcon(HWND i_hwnd)
{
	HICON hicon = setSmallIcon(i_hwnd, -1);
	if (hicon)
		CHECK_TRUE(DestroyIcon(hicon));
}

// remove icon from a window that is set by setBigIcon
void unsetBigIcon(HWND i_hwnd)
{
	HICON hicon = setBigIcon(i_hwnd, -1);
	if (hicon)
		CHECK_TRUE(DestroyIcon(hicon));
}

// resize the window (it does not move the window)
bool resizeWindow(HWND i_hwnd, int i_w, int i_h, bool i_doRepaint)
{
	UINT flag = SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOOWNERZORDER | SWP_NOZORDER;
	if (!i_doRepaint)
		flag |= SWP_NOREDRAW;
	return !!SetWindowPos(i_hwnd, NULL, 0, 0, i_w, i_h, flag);
}

// GetWindowRect WA
bool myGetWindowRect(HWND i_hwnd, RECT *o_rc)
{
	if (!DwmGetWindowAttribute(i_hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, o_rc, sizeof(RECT)))
		return false;
	return true;
}

// Get invisible border offsets introduced in Windows 10.
// GetWindowRect() includes invisible resize handles; DWMWA_EXTENDED_FRAME_BOUNDS
// returns the visually correct rect. The difference gives the border offsets.
// o_border: {left, top, right, bottom} pixels between GetWindowRect and visual rect.
// Add left/top to GetWindowRect.left/top to get the visual edge.
// Subtract right/bottom from GetWindowRect.right/bottom to get the visual edge.
bool getWindowBorderOffsets(HWND i_hwnd, RECT *o_border)
{
	o_border->left = o_border->top = o_border->right = o_border->bottom = 0;
	RECT rcWin, rcDwm;
	if (!GetWindowRect(i_hwnd, &rcWin))
		return false;
	if (FAILED(DwmGetWindowAttribute(i_hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &rcDwm, sizeof(RECT))))
		return true; // DWM unavailable: no invisible border
	o_border->left   = rcDwm.left   - rcWin.left;
	o_border->top    = rcDwm.top    - rcWin.top;
	o_border->right  = rcWin.right  - rcDwm.right;
	o_border->bottom = rcWin.bottom - rcDwm.bottom;
	return true;
}

// get rect of the window in client coordinates
// @return rect of the window in client coordinates
bool getChildWindowRect(HWND i_hwnd, RECT *o_rc)
{
	//if (!DwmGetWindowAttribute( i_hwnd, 0x9 /* DWMWA_EXTENDED_FRAME_BOUNDS */, o_rc, sizeof (RECT) ))
	if (!GetWindowRect(i_hwnd, o_rc))
		return false;
	POINT p = {o_rc->left, o_rc->top};
	HWND phwnd = GetParent(i_hwnd);
	if (!phwnd)
		return false;
	if (!ScreenToClient(phwnd, &p))
		return false;
	o_rc->left = p.x;
	o_rc->top = p.y;
	p.x = o_rc->right;
	p.y = o_rc->bottom;
	ScreenToClient(phwnd, &p);
	o_rc->right = p.x;
	o_rc->bottom = p.y;
	return true;
}

// get toplevel (non-child) window
HWND getToplevelWindow(HWND i_hwnd, bool *io_isMDI)
{
	while (i_hwnd)
	{
		LONG_PTR style = GetWindowLongPtr(i_hwnd, GWL_STYLE);
		if ((style & WS_CHILD) == 0)
			break;
		if (io_isMDI && *io_isMDI)
		{
			LONG_PTR exStyle = GetWindowLongPtr(i_hwnd, GWL_EXSTYLE);
			if (exStyle & WS_EX_MDICHILD)
				return i_hwnd;
		}
		i_hwnd = GetParent(i_hwnd);
	}
	if (io_isMDI)
		*io_isMDI = false;
	return i_hwnd;
}

// move window asynchronously
void asyncMoveWindow(HWND i_hwnd, int i_x, int i_y)
{
	SetWindowPos(i_hwnd, NULL, i_x, i_y, 0, 0,
				 SWP_ASYNCWINDOWPOS | SWP_NOACTIVATE | SWP_NOOWNERZORDER |
					 SWP_NOSIZE | SWP_NOZORDER);
}

// move window asynchronously
void asyncMoveWindow(HWND i_hwnd, int i_x, int i_y, int i_w, int i_h)
{
	SetWindowPos(i_hwnd, NULL, i_x, i_y, i_w, i_h,
				 SWP_ASYNCWINDOWPOS | SWP_NOACTIVATE | SWP_NOOWNERZORDER |
					 SWP_NOZORDER);
}

// resize asynchronously
void asyncResize(HWND i_hwnd, int i_w, int i_h)
{
	SetWindowPos(i_hwnd, NULL, 0, 0, i_w, i_h,
				 SWP_ASYNCWINDOWPOS | SWP_NOACTIVATE | SWP_NOOWNERZORDER |
					 SWP_NOMOVE | SWP_NOZORDER);
}

// get dll version
DWORD getDllVersion(const _TCHAR *i_dllname)
{
	DWORD dwVersion = 0;

	if (HINSTANCE hinstDll = LoadLibrary(i_dllname))
	{
		DLLGETVERSIONPROC pDllGetVersion = (DLLGETVERSIONPROC)GetProcAddress(hinstDll, "DllGetVersion");
		/* Because some DLLs may not implement this function, you
		* must test for it explicitly. Depending on the particular 
		* DLL, the lack of a DllGetVersion function may
		* be a useful indicator of the version.
		*/
		if (pDllGetVersion)
		{
			DLLVERSIONINFO dvi;
			ZeroMemory(&dvi, sizeof(dvi));
			dvi.cbSize = sizeof(dvi);

			HRESULT hr = (*pDllGetVersion)(&dvi);
			if (SUCCEEDED(hr))
				dwVersion = PACKVERSION(dvi.dwMajorVersion, dvi.dwMinorVersion);
		}

		FreeLibrary(hinstDll);
	}
	return dwVersion;
}

// workaround of SetForegroundWindow
bool setForegroundWindow(HWND i_hwnd)
{
	DWORD dwForegroundID = GetWindowThreadProcessId(GetForegroundWindow(), NULL);
	DWORD dwTargetID = GetWindowThreadProcessId(i_hwnd, NULL);
	DWORD dwsptime;

	if (dwForegroundID == dwTargetID) // 同じだったので、SetForegroundWindowを実行して終了。
	{
		if (IsIconic(i_hwnd)) // 最小化されていたら、元に戻す。
		{
			ShowWindow(i_hwnd, SW_RESTORE);
		}
		SetForegroundWindow(i_hwnd);
	}
	else
	{
		if (IsIconic(i_hwnd))
		{
			ShowWindowAsync(i_hwnd, SW_RESTORE); // 最小化されていたら、元に戻す。
		}

		if (!AttachThreadInput(dwTargetID, dwForegroundID, TRUE))
		{
			SetActiveWindow(i_hwnd); // SystemParametersInfo失敗避け

			SystemParametersInfo(SPI_GETFOREGROUNDLOCKTIMEOUT, 0, &dwsptime, 0);
			SystemParametersInfo(SPI_SETFOREGROUNDLOCKTIMEOUT, 0, (void *)0, 0);

			SetActiveWindow(i_hwnd);
			SetForegroundWindow(i_hwnd);

			SystemParametersInfo(SPI_SETFOREGROUNDLOCKTIMEOUT, 0, &dwsptime, 0);

			AttachThreadInput(dwTargetID, dwForegroundID, FALSE);
		}
		else
		{ // AttachThreadInputに失敗したが駄目押しで下記を実行。
			SetActiveWindow(i_hwnd);
			SetForegroundWindow(i_hwnd);
			BringWindowToTop(i_hwnd);
		}
	}
	return true;
}

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// edit control

// get edit control's text size
// @return bytes of text
size_t editGetTextBytes(HWND i_hwnd)
{
	return Edit_GetTextLength(i_hwnd);
}

// delete a line
void editDeleteLine(HWND i_hwnd, size_t i_n)
{
	int len = Edit_LineLength(i_hwnd, i_n);
	if (len < 0)
		return;
	len += 2;
	int index = Edit_LineIndex(i_hwnd, i_n);
	Edit_SetSel(i_hwnd, index, index + len);
	Edit_ReplaceSel(i_hwnd, _T(""));
}

// insert text at last
void editInsertTextAtLast(HWND i_hwnd, const tstring &i_text,
						  size_t i_threshold)
{
	if (i_text.empty())
		return;

	size_t len = editGetTextBytes(i_hwnd);

	if (i_threshold < len)
	{
		Edit_SetSel(i_hwnd, 0, len / 3 * 2);
		Edit_ReplaceSel(i_hwnd, _T(""));
		editDeleteLine(i_hwnd, 0);
		len = editGetTextBytes(i_hwnd);
	}

	Edit_SetSel(i_hwnd, len, len);

	// \n -> \r\n
	Array<_TCHAR> buf(i_text.size() * 2 + 1);
	_TCHAR *d = buf.get();
	const _TCHAR *str = i_text.c_str();
	for (const _TCHAR *s = str; s < str + i_text.size(); ++s)
	{
		if (*s == _T('\0'))
			break;
		if (*s == _T('\n'))
			*d++ = _T('\r');
		*d++ = *s;
	}
	*d = _T('\0');

	Edit_ReplaceSel(i_hwnd, buf.get());
}

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Windows2000/XP specific API

// initialize layerd window
static BOOL WINAPI initalizeLayerdWindow(
	HWND i_hwnd, COLORREF i_crKey, BYTE i_bAlpha, DWORD i_dwFlags)
{
	HMODULE hModule = GetModuleHandle(_T("user32.dll"));
	if (!hModule)
	{
		return FALSE;
	}
	SetLayeredWindowAttributes_t proc =
		reinterpret_cast<SetLayeredWindowAttributes_t>(
			GetProcAddress(hModule, "SetLayeredWindowAttributes"));
	if (setLayeredWindowAttributes)
	{
		setLayeredWindowAttributes = proc;
		return setLayeredWindowAttributes(i_hwnd, i_crKey, i_bAlpha, i_dwFlags);
	}
	else
	{
		return FALSE;
	}
}

// SetLayeredWindowAttributes API
SetLayeredWindowAttributes_t setLayeredWindowAttributes = initalizeLayerdWindow;

// emulate MonitorFromWindow API
static HMONITOR WINAPI emulateMonitorFromWindow(HWND hwnd, DWORD dwFlags)
{
	return reinterpret_cast<HMONITOR>(1); // dummy HMONITOR
}

// initialize MonitorFromWindow API
static HMONITOR WINAPI initializeMonitorFromWindow(HWND hwnd, DWORD dwFlags)
{
	HMODULE hModule = GetModuleHandle(_T("user32.dll"));
	if (!hModule)
		return FALSE;

	FARPROC proc = GetProcAddress(hModule, "MonitorFromWindow");
	if (proc)
		monitorFromWindow =
			reinterpret_cast<HMONITOR(WINAPI *)(HWND, DWORD)>(proc);
	else
		monitorFromWindow = emulateMonitorFromWindow;

	return monitorFromWindow(hwnd, dwFlags);
}

// MonitorFromWindow API
HMONITOR(WINAPI *monitorFromWindow)
(HWND hwnd, DWORD dwFlags) = initializeMonitorFromWindow;

// emulate GetMonitorInfo API
static BOOL WINAPI emulateGetMonitorInfo(HMONITOR hMonitor, LPMONITORINFO lpmi)
{
	if (lpmi->cbSize != sizeof(MONITORINFO))
		return FALSE;

	lpmi->rcMonitor.left = 0;
	lpmi->rcMonitor.top = 0;
	lpmi->rcMonitor.right = GetSystemMetrics(SM_CXFULLSCREEN);
	lpmi->rcMonitor.bottom = GetSystemMetrics(SM_CYFULLSCREEN);
	SystemParametersInfo(SPI_GETWORKAREA, 0,
						 reinterpret_cast<PVOID>(&lpmi->rcWork), FALSE);
	lpmi->dwFlags = MONITORINFOF_PRIMARY;

	return TRUE;
}

// initialize GetMonitorInfo API
static BOOL WINAPI initializeGetMonitorInfo(HMONITOR hMonitor, LPMONITORINFO lpmi)
{
	HMODULE hModule = GetModuleHandle(_T("user32.dll"));
	if (!hModule)
		return FALSE;

	FARPROC proc = GetProcAddress(hModule, "GetMonitorInfoA");
	if (proc)
		getMonitorInfo =
			reinterpret_cast<BOOL(WINAPI *)(HMONITOR, LPMONITORINFO)>(proc);
	else
		getMonitorInfo = emulateGetMonitorInfo;

	return getMonitorInfo(hMonitor, lpmi);
}

// GetMonitorInfo API
BOOL(WINAPI *getMonitorInfo)
(HMONITOR hMonitor, LPMONITORINFO lpmi) = initializeGetMonitorInfo;

// enumalte EnumDisplayMonitors API
static BOOL WINAPI emulateEnumDisplayMonitors(
	HDC hdc, LPRECT lprcClip, MONITORENUMPROC lpfnEnum, LPARAM dwData)
{
	lpfnEnum(reinterpret_cast<HMONITOR>(1), hdc, lprcClip, dwData);
	return TRUE;
}

// initialize EnumDisplayMonitors API
static BOOL WINAPI initializeEnumDisplayMonitors(
	HDC hdc, LPRECT lprcClip, MONITORENUMPROC lpfnEnum, LPARAM dwData)
{
	HMODULE hModule = GetModuleHandle(_T("user32.dll"));
	if (!hModule)
		return FALSE;

	FARPROC proc = GetProcAddress(hModule, "EnumDisplayMonitors");
	if (proc)
		enumDisplayMonitors =
			reinterpret_cast<BOOL(WINAPI *)(HDC, LPRECT, MONITORENUMPROC, LPARAM)>(proc);
	else
		enumDisplayMonitors = emulateEnumDisplayMonitors;

	return enumDisplayMonitors(hdc, lprcClip, lpfnEnum, dwData);
}

// EnumDisplayMonitors API
BOOL(WINAPI *enumDisplayMonitors)
(HDC hdc, LPRECT lprcClip, MONITORENUMPROC lpfnEnum, LPARAM dwData) = initializeEnumDisplayMonitors;

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Windows 10+ DPI Awareness API

typedef DPI_AWARENESS_CONTEXT(WINAPI *PFN_SetThreadDpiAwarenessContext)(DPI_AWARENESS_CONTEXT);

static PFN_SetThreadDpiAwarenessContext s_pfnSetDpi = nullptr;
static bool s_dpiApiInitialized = false;

static void initializeDpiApis()
{
	if (s_dpiApiInitialized)
		return;
	s_dpiApiInitialized = true;
	HMODULE hUser32 = GetModuleHandle(_T("user32.dll"));
	if (!hUser32)
		return;
	s_pfnSetDpi = reinterpret_cast<PFN_SetThreadDpiAwarenessContext>(
		GetProcAddress(hUser32, "SetThreadDpiAwarenessContext"));
}

ScopedPerMonitorDpiAwareness::ScopedPerMonitorDpiAwareness()
	: m_prev(nullptr)
{
	initializeDpiApis();
	if (s_pfnSetDpi)
		m_prev = s_pfnSetDpi(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
}

ScopedPerMonitorDpiAwareness::~ScopedPerMonitorDpiAwareness()
{
	if (s_pfnSetDpi && m_prev)
		s_pfnSetDpi(m_prev);
}

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Windows2000/XP specific API

static BOOL WINAPI
initializeWTSRegisterSessionNotification(HWND hWnd, DWORD dwFlags)
{
	LoadLibrary(_T("wtsapi32.dll"));
	HMODULE hModule = GetModuleHandle(_T("wtsapi32.dll"));
	if (!hModule)
	{
		return FALSE;
	}
	WTSRegisterSessionNotification_t proc =
		reinterpret_cast<WTSRegisterSessionNotification_t>(
			GetProcAddress(hModule, "WTSRegisterSessionNotification"));
	if (proc)
	{
		wtsRegisterSessionNotification = proc;
		return wtsRegisterSessionNotification(hWnd, dwFlags);
	}
	else
	{
		return 0;
	}
}

// WTSRegisterSessionNotification API
WTSRegisterSessionNotification_t wtsRegisterSessionNotification = initializeWTSRegisterSessionNotification;

static BOOL WINAPI initializeWTSUnRegisterSessionNotification(HWND hWnd)
{
	HMODULE hModule = GetModuleHandle(_T("wtsapi32.dll"));
	if (!hModule)
	{
		return FALSE;
	}
	WTSUnRegisterSessionNotification_t proc =
		reinterpret_cast<WTSUnRegisterSessionNotification_t>(
			GetProcAddress(hModule, "WTSUnRegisterSessionNotification"));
	if (proc)
	{
		wtsUnRegisterSessionNotification = proc;
		return wtsUnRegisterSessionNotification(hWnd);
	}
	else
	{
		return 0;
	}
}

// WTSUnRegisterSessionNotification API
WTSUnRegisterSessionNotification_t wtsUnRegisterSessionNotification = initializeWTSUnRegisterSessionNotification;

static DWORD WINAPI initializeWTSGetActiveConsoleSessionId(void)
{
	HMODULE hModule = GetModuleHandle(_T("kernel32.dll"));
	if (!hModule)
	{
		return FALSE;
	}
	WTSGetActiveConsoleSessionId_t proc =
		reinterpret_cast<WTSGetActiveConsoleSessionId_t>(
			GetProcAddress(hModule, "WTSGetActiveConsoleSessionId"));
	if (proc)
	{
		wtsGetActiveConsoleSessionId = proc;
		return wtsGetActiveConsoleSessionId();
	}
	else
	{
		return 0;
	}
}

// WTSGetActiveConsoleSessionId API
WTSGetActiveConsoleSessionId_t wtsGetActiveConsoleSessionId = initializeWTSGetActiveConsoleSessionId;

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Utility

// PathRemoveFileSpec()
tstring pathRemoveFileSpec(const tstring &i_path)
{
	const _TCHAR *str = i_path.c_str();
	const _TCHAR *b = _tcsrchr(str, _T('\\'));
	const _TCHAR *s = _tcsrchr(str, _T('/'));
	if (b && s)
		return tstring(str, MIN(b, s));
	if (b)
		return tstring(str, b);
	if (s)
		return tstring(str, s);
	if (const _TCHAR *c = _tcsrchr(str, _T(':')))
		return tstring(str, c + 1);
	return i_path;
}

// _tgetenv() to _tgetenv_s()
wchar_t *GetEnv(const wchar_t *varname)
{
	size_t size = 0;
	_wgetenv_s(&size, NULL, 0, varname);
	if (size > 0)
	{
		wchar_t *buffer = (wchar_t *)malloc(size * sizeof(wchar_t));
		if (buffer)
		{
			_wgetenv_s(&size, buffer, size, varname);
			return buffer;
		}
	}
	return NULL;
}

typedef BOOL(WINAPI *LPFN_ISWOW64MESSAGE)(void);

LPFN_ISWOW64MESSAGE
fnIsWow64Message = (LPFN_ISWOW64MESSAGE)GetProcAddress(GetModuleHandle(L"user32"), "IsWow64Message");

BOOL IsWow64MessageLocal()
{
	BOOL bIsWow64 = FALSE;

	if (NULL != fnIsWow64Message)
	{
		if (!fnIsWow64Message())
		{
			// handle error
		}
		else
			bIsWow64 = TRUE;
	}
	return bIsWow64;
}

BOOL checkWindowsVersion(DWORD i_major, DWORD i_minor)
{
	DWORDLONG conditionMask = 0;
	OSVERSIONINFOEX osvi;
	memset(&osvi, 0, sizeof(OSVERSIONINFOEX));

	osvi.dwOSVersionInfoSize = sizeof(OSVERSIONINFOEX);
	osvi.dwMajorVersion = i_major;
	osvi.dwMinorVersion = i_minor;

	VER_SET_CONDITION(conditionMask, VER_MAJORVERSION, VER_GREATER_EQUAL);
	VER_SET_CONDITION(conditionMask, VER_MINORVERSION, VER_GREATER_EQUAL);

	// Perform the test.
	return VerifyVersionInfo(&osvi, VER_MAJORVERSION | VER_MINORVERSION, conditionMask);
}

// is the native machine of this Windows ARM64 ? (also true in an emulated process)
bool isArm64Host()
{
	typedef BOOL(WINAPI * IsWow64Process2Fn)(HANDLE, USHORT *, USHORT *);
	HMODULE k32 = GetModuleHandle(L"kernel32.dll");
	IsWow64Process2Fn fn = k32 ? (IsWow64Process2Fn)GetProcAddress(k32, "IsWow64Process2") : NULL;
	if (!fn)
		return false;
	USHORT processMachine = 0, nativeMachine = 0;
	return fn(GetCurrentProcess(), &processMachine, &nativeMachine) && nativeMachine == IMAGE_FILE_MACHINE_ARM64;
}
