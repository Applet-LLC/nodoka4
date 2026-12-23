// nodoka_helper.cpp
// Copyright 2008-2026 applet <applet@bp.iij4u.or.jp>
// License: EPL-2.0 - https://www.eclipse.org/legal/epl-2.0/
//

#include "stdafx.h"
#include "nodoka_helper.h"
#include "nodoka.h"
#include "hook.h"
#include "windowstool.h"
#ifdef NODOKA_HELPER_ARM64
#include "fixscancodemap.h"
#endif
//#include <Msctf.h>
#include "..\sirius_sdk\commonValues.h"

#define MAX_LOADSTRING 100

// The same source builds the x86 helper (nodoka_helper.exe) and the native ARM64 helper
// (nodoka_helper_arm64.exe, NODOKA_HELPER_ARM64). Only the names differ.
#ifdef NODOKA_HELPER_ARM64
#define HELPER_MUTEX_NAME MUTEX_NODOKA_HELPER_ARM64_EXCLUSIVE_RUNNING
#define HELPER_WINDOW_CLASS _T("nodoka_helper_arm64")
#define HELPER_NODOKA_DLL _T("\\nodoka_arm64.dll")
#define HELPER_SIRIUS_DLL_W _T("\\sirius_hook_for_nodoka_arm64.dll")
#define HELPER_SIRIUS_DLL_A "sirius_hook_for_nodoka_arm64.dll"
#else
#define HELPER_MUTEX_NAME MUTEX_NODOKA_HELPER_EXCLUSIVE_RUNNING
#define HELPER_NODOKA_DLL _T("\\nodoka.dll")
#define HELPER_SIRIUS_DLL_W _T("\\sirius_hook_for_nodoka_x86.dll")
#define HELPER_SIRIUS_DLL_A "sirius_hook_for_nodoka_x86.dll"
#endif

typedef SIRIUS_HOOK_API CcommonValues *(*SiriusSetupHookPtr)(DWORD dwMessageId);
typedef SIRIUS_HOOK_API void *(*SiriusReleaseHookPtr)();

// グローバル変数:
HINSTANCE hInst;					 // 現在のインターフェイス
TCHAR szTitle[MAX_LOADSTRING];		 // タイトル バーのテキスト
TCHAR szWindowClass[MAX_LOADSTRING]; // メイン ウィンドウ クラス名

// for Sirius TSF SDK
HMODULE hMsctf = NULL;
SiriusSetupHookPtr mySiriusSetupHook;
SiriusReleaseHookPtr mySiriusReleaseHook;
CcommonValues *pCv;

// このコード モジュールに含まれる関数の宣言を転送します:
ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

int APIENTRY _tWinMain(HINSTANCE hInstance,
					   HINSTANCE hPrevInstance,
					   LPTSTR lpCmdLine,
					   int nCmdShow)
{
	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);

#ifdef NODOKA_HELPER_ARM64
	// One-shot mode for nodoka64.exe -n (issue #39). Must come before the check
	// below, because the resident helper is usually running.
	if (_tcscmp(lpCmdLine, ARM64_HELPER_ARG_UPDATE_SCANCODE_MAP) == 0)
	{
		FixScancodeMap fixScancodeMap;
		int result = fixScancodeMap.inject();
		return (int)ARM64_HELPER_EXIT_CODE(result, fixScancodeMap.getLastError());
	}
#endif

	MSG msg;

	// 二重起動をチェックします。
	HANDLE mutex = CreateMutex((SECURITY_ATTRIBUTES *)NULL, TRUE, HELPER_MUTEX_NAME);
	if (GetLastError() == ERROR_ALREADY_EXISTS)
	{
		return FALSE;
	}

	// グローバル文字列を初期化しています。
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_NODOKA_HELPER, szWindowClass, MAX_LOADSTRING);
#ifdef NODOKA_HELPER_ARM64
	// distinct window class so the x64 nodoka can find and close each helper separately
	_tcscpy_s(szWindowClass, MAX_LOADSTRING, HELPER_WINDOW_CLASS);
#endif
	MyRegisterClass(hInstance);

	// アプリケーションの初期化を実行します:
	if (!InitInstance(hInstance, nCmdShow))
	{
		return FALSE;
	}

	// WinVerifyTrust check for hook DLLs before loading.
	{
		TCHAR modPath[MAX_PATH] = {};
		GetModuleFileName(hInst, modPath, MAX_PATH);
		// pathRemoveFileSpec equivalent
		TCHAR *last = _tcsrchr(modPath, _T('\\'));
		if (last) *last = _T('\0');
		tstring dir(modPath);
		// sirius_hook is optional: verify it only when present (a missing DLL just disables IME state)
		tstring siriusPath = dir + HELPER_SIRIUS_DLL_W;
		bool siriusOK = (GetFileAttributes(siriusPath.c_str()) == INVALID_FILE_ATTRIBUTES)
		             || verifyDllSignature(siriusPath);
		bool hookOK = verifyDllSignature(dir + HELPER_NODOKA_DLL) && siriusOK;
		if (!hookOK)
		{
			OutputDebugString(_T("[nodoka_helper][WARNING] Hook DLL signature verification failed - degraded operation is in progress\n"));
			// Skip hook installation to avoid loading unverified DLLs
			goto skip_hooks;
		}
	}

	CHECK_FALSE(installHooks());

	// load sirius_hook dll
	hMsctf = LoadLibraryA(HELPER_SIRIUS_DLL_A);

	if (hMsctf != NULL)
	{
		mySiriusSetupHook  = (SiriusSetupHookPtr)GetProcAddress(hMsctf, "SiriusSetupHook");
		mySiriusReleaseHook = (SiriusReleaseHookPtr)GetProcAddress(hMsctf, "SiriusReleaseHook");
	}

skip_hooks:
	DWORD wm_sirius_control = RegisterWindowMessage(L"WM_SIRIUS_CONTROL");

	if (mySiriusSetupHook != NULL)
		pCv = mySiriusSetupHook(wm_sirius_control);

	// メイン メッセージ ループ:
	while (GetMessage(&msg, NULL, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	// unload Sirius
	if (mySiriusReleaseHook != NULL)
		mySiriusReleaseHook();
	if (hMsctf != NULL)
		FreeLibrary(hMsctf);

	CHECK_FALSE(uninstallHooks());

	DWORD_PTR dwResult;
	SendMessageTimeout(HWND_BROADCAST, WM_NULL, 0, 0, SMTO_ABORTIFHUNG, 5000, &dwResult);

	if (mutex != NULL)
		CHECK_TRUE(CloseHandle(mutex));

	return (int)msg.wParam;
}

//
//  関数: MyRegisterClass()
//
//  目的: ウィンドウ クラスを登録します。
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
	WNDCLASSEX wcex;
	ZeroMemory(&wcex, sizeof(wcex));
	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.lpfnWndProc = WndProc;
	wcex.hInstance = hInstance;
	wcex.lpszClassName = szWindowClass;

	return RegisterClassEx(&wcex);
}

//
//   関数: InitInstance(HINSTANCE, int)
//
//   目的: インスタンス ハンドルを保存して、メイン ウィンドウを作成します。
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
	HWND hWnd;

	hInst = hInstance; // グローバル変数にインスタンス処理を格納します。

	hWnd = CreateWindowEx(0, szWindowClass, szTitle, WS_OVERLAPPEDWINDOW | WS_DISABLED,
						  0, 0, 0, 0, NULL, NULL, hInstance, NULL);

	return TRUE;
}

//
//  関数: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  目的:  メイン ウィンドウのメッセージを処理します。
//
//  WM_DESTROY	- 中止メッセージを表示して戻る
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_CREATE:
		EnableWindow(hWnd, TRUE);
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}
