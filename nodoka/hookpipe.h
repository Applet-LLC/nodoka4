//~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// hookpipe.h - the pipe that hands the text of &SetImeString to the hook DLL
// Copyright 2008-2026 applet <applet@bp.iij4u.or.jp>
// License: EPL-2.0 - https://www.eclipse.org/legal/epl-2.0/

#ifndef _HOOKPIPE_H
#define _HOOKPIPE_H

#include "misc.h"
#include <tchar.h>
#include <new>

#ifndef GetNamedPipeClientProcessId // Vista or later, hidden by _WIN32_WINNT
EXTERN_C BOOL WINAPI GetNamedPipeClientProcessId(HANDLE, PULONG);
#endif

enum
{
	HOOK_PIPE_MAX_CHARS = 4096, ///< longer texts are refused on both sides
	HOOK_PIPE_TIMEOUT_MS = 500  ///< time for the application to fetch the text
};

/** nodoka side: sends one text.
	Call listen(), tell the application to connect, and call send(). The pipe has to be
	created with FILE_FLAG_OVERLAPPED. Nothing here waits longer than the given time. */
class HookPipeSender
{
	HANDLE m_pipe;
	OVERLAPPED m_overlapped;
	bool m_isPending;

	HookPipeSender(const HookPipeSender &);
	HookPipeSender &operator=(const HookPipeSender &);

	/// wait for the pending operation, or cancel it
	bool finish(DWORD i_timeout, DWORD *o_size)
	{
		if (WaitForSingleObject(m_overlapped.hEvent, i_timeout) != WAIT_OBJECT_0)
			CancelIo(m_pipe);
		// m_overlapped must not be released before the operation has really ended
		m_isPending = false;
		return GetOverlappedResult(m_pipe, &m_overlapped, o_size, TRUE) != FALSE;
	}

	static DWORD getRest(DWORD i_begin, DWORD i_timeout)
	{
		const DWORD elapsed = GetTickCount() - i_begin;
		return elapsed < i_timeout ? i_timeout - elapsed : 0;
	}

public:
	explicit HookPipeSender(HANDLE i_pipe) : m_pipe(i_pipe), m_isPending(false)
	{
		ZeroMemory(&m_overlapped, sizeof(m_overlapped));
		m_overlapped.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
	}

	~HookPipeSender()
	{
		DWORD size;
		if (m_isPending)
			finish(0, &size);
		if (m_overlapped.hEvent)
			CloseHandle(m_overlapped.hEvent);
	}

	/// drop the previous client and accept a new one
	bool listen()
	{
		if (!m_pipe || m_pipe == INVALID_HANDLE_VALUE || !m_overlapped.hEvent)
			return false;
		DisconnectNamedPipe(m_pipe);
		ResetEvent(m_overlapped.hEvent);
		if (ConnectNamedPipe(m_pipe, &m_overlapped))
			return true;
		const DWORD error = GetLastError();
		m_isPending = error == ERROR_IO_PENDING;
		return m_isPending || error == ERROR_PIPE_CONNECTED;
	}

	/// i_pid: the process to send to. Another one, for example an application that was hung
	/// at the previous call, is disconnected.
	bool send(const void *i_data, DWORD i_size, DWORD i_pid, DWORD i_timeout)
	{
		const DWORD begin = GetTickCount();
		DWORD size = 0;
		for (;;)
		{
			if (m_isPending && !finish(getRest(begin, i_timeout), &size))
				break;
			ULONG pid = 0;
			if (GetNamedPipeClientProcessId(m_pipe, &pid) && pid == i_pid)
			{
				ResetEvent(m_overlapped.hEvent);
				size = 0;
				m_isPending = true;
				if (!WriteFile(m_pipe, i_data, i_size, NULL, &m_overlapped) && GetLastError() != ERROR_IO_PENDING)
				{
					m_isPending = false;
					break;
				}
				// The pipe has no buffer, so the write ends when the client has read everything and
				// it is safe to disconnect.
				const bool isSent = finish(getRest(begin, i_timeout), &size) && size == i_size;
				DisconnectNamedPipe(m_pipe);
				return isSent;
			}
			if (getRest(begin, i_timeout) == 0 || !listen())
				break;
		}
		DisconnectNamedPipe(m_pipe);
		return false;
	}
};

/// hook DLL side: receives i_size bytes, the value told by nodoka. NULL if it failed.
/// The text is terminated with 0. Release it with delete[].
inline _TCHAR *receiveFromHookPipe(const _TCHAR *i_name, int i_size)
{
	if (i_size <= 0 || static_cast<int>(HOOK_PIPE_MAX_CHARS * sizeof(_TCHAR)) < i_size || i_size % sizeof(_TCHAR))
		return NULL;
	HANDLE pipe = CreateFile(i_name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (pipe == INVALID_HANDLE_VALUE)
		return NULL;

	const DWORD size = static_cast<DWORD>(i_size);
	_TCHAR *text = new (std::nothrow) _TCHAR[size / sizeof(_TCHAR) + 1];
	DWORD done = 0;
	while (text && done < size)
	{
		DWORD len = 0;
		if (!ReadFile(pipe, reinterpret_cast<BYTE *>(text) + done, size - done, &len, NULL) || len == 0)
		{
			delete[] text;
			text = NULL;
		}
		done += len;
	}
	CloseHandle(pipe);
	if (text)
		text[size / sizeof(_TCHAR)] = _T('\0');
	return text;
}

#endif // !_HOOKPIPE_H
