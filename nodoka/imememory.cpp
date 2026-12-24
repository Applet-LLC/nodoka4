//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// imememory.cpp - remember the IME state of each window (def option ImeMemory)
// Copyright 2008-2026 applet <applet@bp.iij4u.or.jp>
// License: EPL-2.0 - https://www.eclipse.org/legal/epl-2.0/

#include "misc.h"

#include "imememory.h"
#include "stringtool.h"

#include <imm.h>
#include <dwmapi.h>

#ifndef DWMWA_CLOAKED
#define DWMWA_CLOAKED 14
#endif
#ifndef QueryFullProcessImageName // Vista or later, hidden by _WIN32_WINNT
EXTERN_C BOOL WINAPI QueryFullProcessImageNameW(HANDLE, DWORD, LPWSTR, PDWORD);
#endif
#ifndef PROCESS_QUERY_LIMITED_INFORMATION
#define PROCESS_QUERY_LIMITED_INFORMATION 0x1000
#endif

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// ImeModeMemory

// time from the previous check (the first one: from the switch) to each check
static const LONGLONG RESTORE_DELAYS_MS[ImeModeMemory::RESTORE_ATTEMPTS] = {60, 120, 250, 500};

ImeModeMemory::ImeModeMemory(ImeMemoryPort *i_port)
	: m_port(i_port), m_mode(ImeMemoryMode_off)
{
	leave();
}

void ImeModeMemory::leave()
{
	m_hasContext = false;
	m_enteredAt = 0;
	m_isAway = false;
	m_wasInStartOrSearch = false;
	m_changesAtEnter = 0;
	m_changesSeen = 0;
	m_watchUntil = 0;
	m_imeKeysAtEnter = 0;
	m_want = ImeMemoryState();
	m_isRestoring = false;
	m_attempt = 0;
	m_wasMatchedLate = false;
	m_matchedLateAt = 0;
	m_dueAt = 0;
	m_suppressUntil = 0;
	m_settled = ImeMemoryState();
	m_candidate = ImeMemoryState();
	m_candidateSince = 0;
	m_lastReadAt = 0;
	m_mustRead = false;
}

void ImeModeMemory::tick(ImeMemoryMode i_mode, bool i_isActive)
{
	if (m_mode != i_mode)
	{
		m_mode = i_mode;
		m_entries.clear();
		m_carry = ImeMemoryState();
		leave();
	}
	if (m_mode == ImeMemoryMode_off)
		return;
	if (!i_isActive)
	{
		leave();
		return;
	}

	ImeMemoryTarget target;
	if (!m_port->getCurrent(&target))
	{
		// the task bar, the start menu etc.: coming back to the same window is not a switch
		m_isAway = true;
		if (m_port->isStartOrSearch())
			m_wasInStartOrSearch = true;
		return;
	}

	const LONGLONG now = m_port->getNow();
	// Windows copies the state of the start menu and the search to the window under them when
	// they are closed, so the state is restored. But a state that the user has just chosen and
	// that is not remembered yet must not be overwritten with the old one.
	const bool isUndecided = m_candidate.m_isKnown && !(m_settled.m_isKnown && m_settled.isSame(m_candidate));
	if (!m_hasContext || m_context != target || (m_isAway && m_wasInStartOrSearch && !isUndecided))
		enter(target, now);
	else if (m_isAway)
	{
		m_candidate = ImeMemoryState();
		m_mustRead = true; // the state may have been changed from the task bar
	}
	m_isAway = false;
	m_wasInStartOrSearch = false;

	if (m_port->isTemporary())
	{
		// neither remember the temporary state nor overwrite it
		m_candidate = ImeMemoryState();
		m_mustRead = true;
		return;
	}
	const LONG changes = m_port->getChangeCount();
	if (changes != m_changesSeen)
	{
		// The key of such a function is not sent to Windows, so getInputAge() does not show it.
		m_changesSeen = changes;
		m_watchUntil = now + RECENT_INPUT_MS;
	}
	if (m_want.m_isKnown && changes != m_changesAtEnter)
	{
		// a nodoka function was used to change the IME: it wins. What differs from the
		// state before it is the user's choice.
		m_settled = m_want;
		m_want = ImeMemoryState();
		m_isRestoring = false;
		m_mustRead = true;
	}

	if (m_isRestoring)
	{
		if (m_dueAt <= now)
			restore(now);
	}
	else if (m_suppressUntil <= now && OBSERVE_INTERVAL_MS <= now - m_lastReadAt && shouldObserve(now))
		observe(now);
}

DWORD ImeModeMemory::getWait(DWORD i_max)
{
	if (!m_hasContext || m_isAway || !m_isRestoring)
		return i_max;
	const LONGLONG wait = m_dueAt - m_port->getNow();
	if (wait <= 0)
		return m_port->isTemporary() ? i_max : 0;
	return wait < i_max ? static_cast<DWORD>(wait) : i_max;
}

void ImeModeMemory::enter(const ImeMemoryTarget &i_target, LONGLONG i_now)
{
	leave();
	m_hasContext = true;
	m_context = i_target;
	m_enteredAt = i_now;
	m_changesAtEnter = m_changesSeen = m_port->getChangeCount();
	m_imeKeysAtEnter = m_port->getImeKeyCount();
	m_lastReadAt = i_now - OBSERVE_INTERVAL_MS;
	m_mustRead = true;
	if (m_mode == ImeMemoryMode_carry)
		m_want = m_carry;
	else
	{
		Entries::const_iterator i = m_entries.find(i_target);
		if (i != m_entries.end())
			m_want = i->second.m_state;
	}
	if (m_want.m_isKnown)
		startRestore(i_now + RESTORE_DELAYS_MS[0]);
}

void ImeModeMemory::startRestore(LONGLONG i_dueAt)
{
	m_isRestoring = true;
	m_attempt = 0;
	m_wasMatchedLate = false;
	m_dueAt = i_dueAt;
}

void ImeModeMemory::restore(LONGLONG i_now)
{
	const ImeMemoryState want = m_want;
	ImeMemoryState state = m_port->read(m_context);
	bool isWritten = false;
	if (state.m_isKnown && !state.isSame(want))
	{
		// Either the user changed the state, or the state of the previous window was copied.
		// Once a key that may switch the IME has been pressed in this window, never write: it
		// does not matter whether the state was right before, because the first check often
		// reads a stale value. Until the second check nothing else counts, as the user may be
		// typing or still releasing Alt+Tab. After it any input does.
		if (m_port->getImeKeyCount() != m_imeKeysAtEnter ||
			(m_wasMatchedLate && m_port->getInputAge() <= i_now - m_matchedLateAt))
		{
			m_port->log(ImeMemoryPort::Event_leftToUser, m_context, state, i_now - m_enteredAt);
			settle(want, i_now);
			m_suppressUntil = 0; // start to observe at once
			m_mustRead = true;
			return;
		}
		m_port->write(m_context, want);
		isWritten = true;
		state = m_port->read(m_context);
	}
	if (state.m_isKnown && state.isSame(want))
	{
		if (isWritten)
			m_port->log(ImeMemoryPort::Event_restored, m_context, state, i_now - m_enteredAt);
		if (CONFIRM_ATTEMPT <= m_attempt)
		{
			settle(state, i_now);
			return;
		}
		if (0 < m_attempt && !m_wasMatchedLate)
		{
			m_wasMatchedLate = true;
			m_matchedLateAt = i_now;
		}
	}
	else if (isWritten)
		m_port->log(ImeMemoryPort::Event_written, m_context, want, i_now - m_enteredAt);

	if (++m_attempt < RESTORE_ATTEMPTS)
	{
		m_dueAt = i_now + RESTORE_DELAYS_MS[m_attempt];
		return;
	}

	m_isRestoring = false;
	if (!state.m_isKnown)
		return; // m_want is left: the restore starts again when the window becomes readable
	m_port->log(ImeMemoryPort::Event_gaveUp, m_context, state, i_now - m_enteredAt);
	settle(state, i_now); // m_carry is not changed, so that the state does not spread
}

// end of a restore
void ImeModeMemory::settle(const ImeMemoryState &i_state, LONGLONG i_now)
{
	m_isRestoring = false;
	m_want = ImeMemoryState();
	m_settled = i_state;
	m_candidate = ImeMemoryState();
	m_suppressUntil = i_now + SUPPRESS_MS;
	if (m_mode == ImeMemoryMode_window)
		remember(i_state, i_now);
}

// Reading sends messages to the application, so do it only after an input, after a nodoka
// function that changes the IME, or until the state is decided.
bool ImeModeMemory::shouldObserve(LONGLONG i_now)
{
	return m_mustRead || i_now < m_watchUntil ||
		   (m_candidate.m_isKnown && !(m_settled.m_isKnown && m_settled.isSame(m_candidate))) ||
		   m_port->getInputAge() < RECENT_INPUT_MS;
}

void ImeModeMemory::observe(LONGLONG i_now)
{
	m_lastReadAt = i_now;
	m_mustRead = false;
	const ImeMemoryState state = m_port->read(m_context);
	if (!state.m_isKnown)
	{
		m_candidate = ImeMemoryState();
		return;
	}
	if (m_want.m_isKnown)
	{
		// the window was unreadable and is readable now
		startRestore(i_now);
		restore(i_now);
		return;
	}
	if (!m_candidate.m_isKnown || !m_candidate.isSame(state))
	{
		m_candidate = state;
		m_candidateSince = i_now;
		return;
	}
	if (i_now - m_candidateSince < STABLE_MS)
		return;
	if (m_settled.m_isKnown && m_settled.isSame(state))
		return;

	const bool isChangedByUser = m_settled.m_isKnown;
	m_settled = state;
	if (m_mode == ImeMemoryMode_window)
		remember(state, i_now);
	else if (isChangedByUser || !m_carry.m_isKnown)
		m_carry = state;
	else
		return;
	m_port->log(ImeMemoryPort::Event_remembered, m_context, state, i_now - m_enteredAt);
}

void ImeModeMemory::remember(const ImeMemoryState &i_state, LONGLONG i_now)
{
	Entry &entry = m_entries[m_context];
	entry.m_state = i_state;
	entry.m_time = i_now;
	if (m_entries.size() <= MAX_ENTRIES)
		return;

	// closed windows first
	for (Entries::iterator i = m_entries.begin(); i != m_entries.end();)
		if (i->first != m_context && !m_port->isAlive(i->first))
			m_entries.erase(i++);
		else
			++i;
	// then the oldest one
	while (MAX_ENTRIES < m_entries.size())
	{
		Entries::iterator oldest = m_entries.end();
		for (Entries::iterator i = m_entries.begin(); i != m_entries.end(); ++i)
			if (i->first != m_context && (oldest == m_entries.end() || i->second.m_time < oldest->second.m_time))
				oldest = i;
		m_entries.erase(oldest);
	}
}

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// ImeKeyDetector

bool ImeKeyDetector::feed(USHORT i_scanCode, bool i_isE0, bool i_isE1, bool i_isUp)
{
	if (i_isE1) // Pause, and the mouse events of nodoka
		return false;
	bool isImeKey = false;
	switch (i_scanCode)
	{
	case 0x1d: // Control
		m_isControl = !i_isUp;
		return false;
	case 0x2a: // Shift (E0-0x2a is not a key)
	case 0x36:
		if (!i_isE0)
			m_isShift = !i_isUp;
		return false;
	case 0x5b: // Windows
	case 0x5c:
		if (i_isE0)
			m_isWindows = !i_isUp;
		return false;
	case 0x29: // hankaku/zenkaku, or Alt+` with the US layout
	case 0x3a: // eisuu, CapsLock
	case 0x70: // hiragana/katakana
	case 0x79: // henkan
	case 0x7b: // muhenkan
	case 0x71: // the language keys of Korean and Mac keyboards
	case 0x72:
		isImeKey = !i_isE0;
		break;
	case 0x39: // Control/Shift/Windows + Space
		isImeKey = !i_isE0 && (m_isControl || m_isShift || m_isWindows);
		break;
	default:
		break;
	}
	if (i_isUp)
	{
		if (m_held == i_scanCode && !i_isE0)
			m_held = 0;
		return false;
	}
	if (!isImeKey || m_held == i_scanCode)
		return false;
	m_held = i_scanCode;
	return true;
}

//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// ImeMemoryWin32Port

#ifndef WM_IME_CONTROL
#define WM_IME_CONTROL 0x0283
#endif
static const WPARAM IMC_GETCONVERSIONMODE_ = 0x0001;
static const WPARAM IMC_SETCONVERSIONMODE_ = 0x0002;
static const WPARAM IMC_GETOPENSTATUS_ = 0x0005;
static const WPARAM IMC_SETOPENSTATUS_ = 0x0006;

// ask the IME window of an application. false if it is elevated above nodoka or hung.
static bool sendImeControl(HWND i_imeWindow, WPARAM i_command, LPARAM i_value, DWORD *o_result)
{
	DWORD_PTR result = 0;
	if (!SendMessageTimeout(i_imeWindow, WM_IME_CONTROL, i_command, i_value, SMTO_ABORTIFHUNG, 100, &result))
		return false;
	if (o_result)
		*o_result = static_cast<DWORD>(result);
	return true;
}

static bool isOneOf(const _TCHAR *i_name, const _TCHAR *const *i_list, size_t i_count)
{
	for (size_t i = 0; i < i_count; ++i)
		if (_tcsicmp(i_name, i_list[i]) == 0)
			return true;
	return false;
}

ImeMemoryWin32Port::ImeMemoryWin32Port(const ImeMemoryActivity *i_activity)
	: m_activity(i_activity), m_cachedPid(0), m_cachedAt(0), m_isCachedShell(false), m_isCachedExplorer(false),
	  m_isCachedStartOrSearch(false), m_isStartOrSearch(false)
{
	QueryPerformanceFrequency(&m_frequency);
}

LONGLONG ImeMemoryWin32Port::getNow()
{
	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	return now.QuadPart / m_frequency.QuadPart * 1000 + now.QuadPart % m_frequency.QuadPart * 1000 / m_frequency.QuadPart;
}

LONGLONG ImeMemoryWin32Port::getInputAge()
{
	LASTINPUTINFO info;
	info.cbSize = sizeof(info);
	return GetLastInputInfo(&info) ? static_cast<LONGLONG>(GetTickCount() - info.dwTime) : MAXLONGLONG;
}

// task bar, menus, start menu, search, lock screen etc. Sets m_isStartOrSearch too.
bool ImeMemoryWin32Port::isShellWindow(HWND i_hwnd, DWORD i_pid)
{
	static const _TCHAR *const classes[] = {
		_T("Shell_TrayWnd"), _T("Shell_SecondaryTrayWnd"), _T("NotifyIconOverflowWindow"),
		_T("TopLevelWindowForOverflowXamlIsland"), _T("#32768"), _T("Windows.UI.Core.CoreWindow"),
		_T("XamlExplorerHostIslandWindow"), _T("ForegroundStaging"), _T("MultitaskingViewFrame"),
		_T("TaskListThumbnailWnd"), _T("SysShadow"),
	};
	static const _TCHAR *const processes[] = {
		_T("StartMenuExperienceHost.exe"), _T("SearchHost.exe"), _T("SearchApp.exe"),
		_T("ShellExperienceHost.exe"), _T("TextInputHost.exe"), _T("LockApp.exe"), _T("ShellHost.exe"),
	};
	static const _TCHAR *const startOrSearch[] = {
		_T("StartMenuExperienceHost.exe"), _T("SearchHost.exe"), _T("SearchApp.exe"), _T("SearchUI.exe"),
	};
	static const _TCHAR *const explorerFileClasses[] = {
		_T("CabinetWClass"), _T("ExploreWClass"), _T("#32770"),
	};

	const LONGLONG now = getNow();
	if (m_cachedPid != i_pid || 30000 < now - m_cachedAt)
	{
		_TCHAR path[MAX_PATH * 2] = _T("");
		HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, i_pid);
		if (process)
		{
			DWORD size = NUMBER_OF(path);
			if (!QueryFullProcessImageNameW(process, 0, path, &size))
				path[0] = _T('\0');
			CloseHandle(process);
		}
		const _TCHAR *name = _tcsrchr(path, _T('\\'));
		name = name ? name + 1 : path;
		m_isCachedShell = isOneOf(name, processes, NUMBER_OF(processes));
		m_isCachedExplorer = _tcsicmp(name, _T("explorer.exe")) == 0;
		m_isCachedStartOrSearch = isOneOf(name, startOrSearch, NUMBER_OF(startOrSearch));
		m_cachedPid = i_pid;
		m_cachedAt = now;
	}
	m_isStartOrSearch = m_isCachedStartOrSearch;

	_TCHAR className[256];
	if (!GetClassName(i_hwnd, className, NUMBER_OF(className)))
		className[0] = _T('\0');
	return m_isCachedShell || m_isCachedStartOrSearch || isOneOf(className, classes, NUMBER_OF(classes)) ||
		   (m_isCachedExplorer && !isOneOf(className, explorerFileClasses, NUMBER_OF(explorerFileClasses)));
}

bool ImeMemoryWin32Port::getCurrent(ImeMemoryTarget *o_target)
{
	m_isStartOrSearch = false;
	HWND hwnd = GetForegroundWindow();
	if (!hwnd || !IsWindowVisible(hwnd))
		return false;
	DWORD pid = 0;
	GetWindowThreadProcessId(hwnd, &pid);
	if (!pid || pid == GetCurrentProcessId())
		return false;
	// a closed search or start menu can stay in the foreground without being shown
	DWORD cloaked = 0;
	if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked)
		return false;
	if (isShellWindow(hwnd, pid))
		return false;
	*o_target = ImeMemoryTarget(hwnd, pid);
	return true;
}

HWND ImeMemoryWin32Port::getImeWindow(HWND i_foreground) const
{
	GUITHREADINFO info;
	ZeroMemory(&info, sizeof(info));
	info.cbSize = sizeof(info);
	const DWORD threadId = GetWindowThreadProcessId(i_foreground, NULL);
	const bool hasFocus = threadId && GetGUIThreadInfo(threadId, &info) && info.hwndFocus;
	return ImmGetDefaultIMEWnd(hasFocus ? info.hwndFocus : i_foreground);
}

ImeMemoryState ImeMemoryWin32Port::read(const ImeMemoryTarget &i_target)
{
	if (GetForegroundWindow() != i_target.m_hwnd)
		return ImeMemoryState();
	HWND ime = getImeWindow(i_target.m_hwnd);
	DWORD isOpen = 0, mode = 0;
	if (!ime || !sendImeControl(ime, IMC_GETOPENSTATUS_, 0, &isOpen))
		return ImeMemoryState();
	if (isOpen && !sendImeControl(ime, IMC_GETCONVERSIONMODE_, 0, &mode))
		return ImeMemoryState();
	if (GetForegroundWindow() != i_target.m_hwnd) // switched while reading
		return ImeMemoryState();
	return ImeMemoryState(isOpen != 0, mode);
}

void ImeMemoryWin32Port::write(const ImeMemoryTarget &i_target, const ImeMemoryState &i_want)
{
	HWND ime = getImeWindow(i_target.m_hwnd);
	if (!ime || GetForegroundWindow() != i_target.m_hwnd)
		return;
	if (!sendImeControl(ime, IMC_SETOPENSTATUS_, i_want.m_isOpen, NULL) || !i_want.m_isOpen)
		return;
	DWORD current = 0;
	if (!sendImeControl(ime, IMC_GETCONVERSIONMODE_, 0, &current))
		return;
	const DWORD mode = (current & ~ImeMemoryState::MODE_MASK) | (i_want.m_mode & ImeMemoryState::MODE_MASK);
	if (mode != current && GetForegroundWindow() == i_target.m_hwnd)
		sendImeControl(ime, IMC_SETCONVERSIONMODE_, static_cast<LPARAM>(mode), NULL);
}

bool ImeMemoryWin32Port::isAlive(const ImeMemoryTarget &i_target)
{
	DWORD pid = 0;
	return IsWindow(i_target.m_hwnd) && GetWindowThreadProcessId(i_target.m_hwnd, &pid) && pid == i_target.m_pid;
}
