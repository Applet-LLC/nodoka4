//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// imememory.h - remember the IME state of each window (def option ImeMemory)
// Copyright 2008-2026 applet <applet@bp.iij4u.or.jp>
// License: EPL-2.0 - https://www.eclipse.org/legal/epl-2.0/

#ifndef _IMEMEMORY_H
#define _IMEMEMORY_H

#include <windows.h>
#include <map>

/// def option ImeMemory
enum ImeMemoryMode
{
	ImeMemoryMode_off,	  ///< do nothing (default)
	ImeMemoryMode_window, ///< remember the state of each top-level window
	ImeMemoryMode_carry,  ///< carry the last state chosen by the user to the next window
};

/// a top-level window. Window handles are reused, so the process ID is a part of the key.
struct ImeMemoryTarget
{
	HWND m_hwnd;
	DWORD m_pid;

	ImeMemoryTarget() : m_hwnd(NULL), m_pid(0) {}
	ImeMemoryTarget(HWND i_hwnd, DWORD i_pid) : m_hwnd(i_hwnd), m_pid(i_pid) {}
	bool operator==(const ImeMemoryTarget &i_o) const { return m_hwnd == i_o.m_hwnd && m_pid == i_o.m_pid; }
	bool operator!=(const ImeMemoryTarget &i_o) const { return !(*this == i_o); }
	bool operator<(const ImeMemoryTarget &i_o) const
	{
		return m_hwnd != i_o.m_hwnd ? m_hwnd < i_o.m_hwnd : m_pid < i_o.m_pid;
	}
};

/// IME state of a window
struct ImeMemoryState
{
	/// IME_CMODE_NATIVE | IME_CMODE_KATAKANA | IME_CMODE_FULLSHAPE. The other bits (roman
	/// input etc.) are the user's setting in each application: never compared, never written.
	static const DWORD MODE_MASK = 0x0001 | 0x0002 | 0x0008;

	bool m_isKnown; ///< false if it could not be read
	bool m_isOpen;
	DWORD m_mode; ///< conversion mode

	ImeMemoryState() : m_isKnown(false), m_isOpen(false), m_mode(0) {}
	ImeMemoryState(bool i_isOpen, DWORD i_mode) : m_isKnown(true), m_isOpen(i_isOpen), m_mode(i_mode) {}

	/// same ON/OFF and, if ON, the same input mode
	bool isSame(const ImeMemoryState &i_o) const
	{
		return m_isOpen == i_o.m_isOpen && (!m_isOpen || ((m_mode ^ i_o.m_mode) & MODE_MASK) == 0);
	}
};

/// what ImeModeMemory needs from outside (a fake one is used for tests)
class ImeMemoryPort
{
public:
	virtual ~ImeMemoryPort() {}
	/// the foreground window. false if it is not a target (none, nodoka itself, shell, invisible)
	virtual bool getCurrent(ImeMemoryTarget *o_target) = 0;
	/// call it after getCurrent() returned false: whether the start menu or the search is in the foreground
	virtual bool isStartOrSearch() = 0;
	/// unknown if the window is no longer in the foreground or cannot be read
	virtual ImeMemoryState read(const ImeMemoryTarget &i_target) = 0;
	/// whether it took effect has to be checked with read()
	virtual void write(const ImeMemoryTarget &i_target, const ImeMemoryState &i_want) = 0;
	virtual bool isAlive(const ImeMemoryTarget &i_target) = 0;

	virtual LONGLONG getNow() = 0;		///< [ms], monotonic
	virtual LONGLONG getInputAge() = 0; ///< [ms] since the last key or mouse input
	/// counts the IME changes requested by nodoka functions (&SetImeStatus etc.)
	virtual LONG getChangeCount() = 0;
	/// counts the key presses that may switch the IME
	virtual LONG getImeKeyCount() = 0;
	/// &SetImeString is changing the IME state for a moment
	virtual bool isTemporary() = 0;

	enum Event
	{
		Event_restored,	  ///< i_state was restored
		Event_written,	  ///< i_state was written, but has not taken effect yet
		Event_leftToUser, ///< the restore was stopped at i_state, because the user changed the IME
		Event_gaveUp,	  ///< the state could not be restored; i_state is accepted
		Event_remembered  ///< i_state, chosen by the user, was remembered
	};
	/// i_elapsed: [ms] since the window came to the foreground
	virtual void log(Event i_event, const ImeMemoryTarget &i_target, const ImeMemoryState &i_state, LONGLONG i_elapsed) = 0;
};

/** remembers and restores the IME state when the foreground window changes.
	Use it from one thread. The timing was measured with real applications:
	- Between windows of one process (Notepad of Windows 11 etc.) the state of the previous
	  window is copied 90 to 170 ms after the switch. So the state is checked 60, 180 and
	  430 ms after the switch even if it is already right, and once more at 930 ms if not.
	- If it still differs, the state of the window is accepted.
	- After a key that may switch the IME was pressed in the window, nothing is written.
	- Changes within 250 ms after a restore are not taken as the user's.
	- A state that lasts 150 ms is remembered as the user's choice. */
class ImeModeMemory
{
public:
	enum
	{
		RESTORE_ATTEMPTS = 4,
		CONFIRM_ATTEMPT = 2, ///< finish at this check (0 origin) or later
		SUPPRESS_MS = 250,
		STABLE_MS = 150,
		OBSERVE_INTERVAL_MS = 100,
		RECENT_INPUT_MS = 600, ///< keep reading for this time after an input or a nodoka function
		MAX_ENTRIES = 256
	};

	explicit ImeModeMemory(ImeMemoryPort *i_port);

	/// call it when the foreground window may have changed, and at least every 100 ms.
	/// i_isActive: not paused, and the session is not locked
	void tick(ImeMemoryMode i_mode, bool i_isActive);

	/// [ms] until tick() has something to do, at most i_max
	DWORD getWait(DWORD i_max);

	size_t getCount() const { return m_entries.size(); }

private:
	struct Entry
	{
		ImeMemoryState m_state;
		LONGLONG m_time;
	};
	typedef std::map<ImeMemoryTarget, Entry> Entries;

	ImeMemoryPort *m_port;
	Entries m_entries;		// for ImeMemoryMode_window
	ImeMemoryState m_carry; // for ImeMemoryMode_carry
	ImeMemoryMode m_mode;

	bool m_hasContext;
	ImeMemoryTarget m_context; // the current window
	LONGLONG m_enteredAt;
	bool m_isAway;			   // the shell etc. is in the foreground for a while
	bool m_wasInStartOrSearch; // ... and it was the start menu or the search
	LONG m_changesAtEnter;
	LONG m_changesSeen;
	LONGLONG m_watchUntil; // keep reading after a nodoka function changed the IME
	LONG m_imeKeysAtEnter;
	ImeMemoryState m_want; // the state to restore, known only while it is wanted
	bool m_isRestoring;
	int m_attempt;
	bool m_wasMatchedLate; // the wanted state was seen at the second check or later
	LONGLONG m_matchedLateAt;
	LONGLONG m_dueAt;
	LONGLONG m_suppressUntil;
	ImeMemoryState m_settled;	// a different state means that the user changed it
	ImeMemoryState m_candidate; // a state that has not lasted long enough yet
	LONGLONG m_candidateSince;
	LONGLONG m_lastReadAt;
	bool m_mustRead; // read once even without an input

	void leave();
	void enter(const ImeMemoryTarget &i_target, LONGLONG i_now);
	void startRestore(LONGLONG i_dueAt);
	void restore(LONGLONG i_now);
	void settle(const ImeMemoryState &i_state, LONGLONG i_now);
	bool shouldObserve(LONGLONG i_now);
	void observe(LONGLONG i_now);
	void remember(const ImeMemoryState &i_state, LONGLONG i_now);
};

/// finds the key presses, among the scan codes sent to Windows, that may switch the IME
class ImeKeyDetector
{
	bool m_isControl, m_isWindows, m_isShift;
	USHORT m_held; // to ignore auto repeat

public:
	ImeKeyDetector() : m_isControl(false), m_isWindows(false), m_isShift(false), m_held(0) {}
	bool feed(USHORT i_scanCode, bool i_isE0, bool i_isE1, bool i_isUp);
};

/// notes from the other threads of nodoka. All members are safe to use from any thread.
class ImeMemoryActivity
{
	volatile LONG m_changes;
	volatile LONG m_imeKeys;
	volatile LONG m_temporary;
	volatile LONG m_temporaryEnd; // GetTickCount()
	volatile LONG m_hasTemporaryEnd;

public:
	/// the hook DLL handles &SetImeString asynchronously; ignore the IME state for this time
	enum { TEMPORARY_TAIL_MS = 500 };

	ImeMemoryActivity() : m_changes(0), m_imeKeys(0), m_temporary(0), m_temporaryEnd(0), m_hasTemporaryEnd(0) {}
	void noteChange() { InterlockedIncrement(&m_changes); }
	void noteImeKey() { InterlockedIncrement(&m_imeKeys); }
	void beginTemporary() { InterlockedIncrement(&m_temporary); }
	void endTemporary()
	{
		InterlockedExchange(&m_temporaryEnd, static_cast<LONG>(GetTickCount()));
		InterlockedExchange(&m_hasTemporaryEnd, 1);
		InterlockedDecrement(&m_temporary);
	}
	LONG getChanges() const { return m_changes; }
	LONG getImeKeys() const { return m_imeKeys; }
	bool isTemporary() const
	{
		return 0 < m_temporary ||
			   (m_hasTemporaryEnd && GetTickCount() - static_cast<DWORD>(m_temporaryEnd) < TEMPORARY_TAIL_MS);
	}
};

/// ImeMemoryPort for the real windows. log() is left to the user of this class.
class ImeMemoryWin32Port : public ImeMemoryPort
{
	const ImeMemoryActivity *m_activity;
	LARGE_INTEGER m_frequency;
	DWORD m_cachedPid; // the process of m_isCachedShell and m_isCachedExplorer
	LONGLONG m_cachedAt;
	bool m_isCachedShell;
	bool m_isCachedExplorer;

	bool m_isCachedStartOrSearch;
	bool m_isStartOrSearch; // result of the last getCurrent()

	bool isShellWindow(HWND i_hwnd, DWORD i_pid);
	HWND getImeWindow(HWND i_foreground) const;

public:
	explicit ImeMemoryWin32Port(const ImeMemoryActivity *i_activity);
	bool getCurrent(ImeMemoryTarget *o_target);
	bool isStartOrSearch() { return m_isStartOrSearch; }
	ImeMemoryState read(const ImeMemoryTarget &i_target);
	void write(const ImeMemoryTarget &i_target, const ImeMemoryState &i_want);
	bool isAlive(const ImeMemoryTarget &i_target);
	LONGLONG getNow();
	LONGLONG getInputAge();
	LONG getChangeCount() { return m_activity->getChanges(); }
	LONG getImeKeyCount() { return m_activity->getImeKeys(); }
	bool isTemporary() { return m_activity->isTemporary(); }
};

#endif // !_IMEMEMORY_H
