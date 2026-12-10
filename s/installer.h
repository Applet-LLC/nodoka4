///////////////////////////////////////////////////////////////////////////////
// installer.h
// Copyright 2008-2026 applet <applet@bp.iij4u.or.jp>
// License: EPL-2.0 - https://www.eclipse.org/legal/epl-2.0/

#ifndef _INSTALLER_H
#define _INSTALLER_H

#define NODOKAD_FILTER_KEY _T("System\\CurrentControlSet\\Control\\Class\\{4D36E96B-E325-11CE-BFC1-08002BE10318}")
#define NODOKAD_SERVICE_KEY _T("SYSTEM\\CurrentControlSet\\Services\\nodokad")

#define DBG_PRINT_LENGTH 1440

inline void DBG_PRINT(const _TCHAR *fmt, ...)
{
	_TCHAR buf[DBG_PRINT_LENGTH];
	va_list ap;
	va_start(ap, fmt);
	_vsntprintf_s(buf, DBG_PRINT_LENGTH, _TRUNCATE, fmt, ap);
	va_end(ap);
	OutputDebugString(buf);
}

namespace Installer
{
/////////////////////////////////////////////////////////////////////////////
// SetupFile

// files to copy
namespace SetupFile
{
enum Kind
{
	File,
	Dir,
	Dll,
};

enum OS
{
	ALL,
	W9x, // W95, W98,
	NT,
	NT4,
	W2k,
	XP, // W2k includes XP
	NTx86,
	NT4x86,
	W2kx86,
	XPx86,
	AMD64,
	ARM64,
	// x64版アプリ本体のファイル用: ネイティブAMD64ホストと、x64版アプリを
	// Windowsのエミュレーション(Prism)で動かすARM64ホストの両方で真になる。
	// nodokad2等の「ネイティブでなければ動かないドライバファイル」には使わないこと
	// (それらは厳密な AMD64/ARM64 で区別する)。
	AMD64OrARM64,
};

enum Destination
{
	ToDest,
	ToDriver,
	ToDot,
};

enum Flag
{
	Normal = 1,
};

struct Data
{
	Kind m_kind;
	OS m_os;
	u_int32 m_flags; /// user defined flags
	const _TCHAR *m_from;
	Destination m_destination;
	const _TCHAR *m_to;
};
} // namespace SetupFile

/////////////////////////////////////////////////////////////////////////////
// Locale / StringResource

enum Locale
{
	LOCALE_Japanese_Japan_932 = 0,
	LOCALE_C = 1,
};

struct StringResource
{
	UINT m_id;
	_TCHAR *m_str;
};

class Resource
{
	const StringResource *m_stringResources;

	Locale m_locale;

public:
	// constructor
	Resource(const StringResource *i_stringResources);
	Resource(const StringResource *i_stringResources, Locale i_locale)
		: m_stringResources(i_stringResources), m_locale(i_locale) {}

	// get resource string
	const _TCHAR *loadString(UINT i_id);

	// locale
	Locale getLocale() const { return m_locale; }
};

/////////////////////////////////////////////////////////////////////////////
// Utility Functions

// createLink - uses the shell's IShellLink and IPersistFile interfaces
//   to create and store a shortcut to the specified object.
HRESULT createLink(LPCTSTR i_pathObj, LPCTSTR i_pathLink, LPCTSTR i_desc,
				   LPCTSTR i_workingDirectory = NULL, int argMK = 0);

// create file extension information
void createFileExtension(const tstringi &i_ext, const tstring &i_contentType,
						 const tstringi &i_fileType,
						 const tstring &i_fileTypeName,
						 const tstringi &i_iconPath,
						 const tstring &i_command);

// remove file extension information
void removeFileExtension(const tstringi &i_ext, const tstringi &i_fileType);

// create uninstallation information
void createUninstallInformation(const tstringi &i_name,
								const tstring &i_displayName,
								const tstring &i_commandLine);

// remove uninstallation information
void removeUninstallInformation(const tstringi &i_name);

// enable "Last Known Good Configuration" (前回正常起動時の構成)
void enableLastKnownGoodConfiguration();

// normalize path
tstringi normalizePath(tstringi i_path);

// create deep directory
bool createDirectories(const _TCHAR *i_folder);

// get driver directory
tstringi getDriverDirectory();

// get current directory
tstringi getModuleDirectory();

// get start menu name
tstringi getStartMenuName(const tstringi &i_shortcutName);

// get the old start menu name (directly under the programs folder, before the Applet folder was introduced)
tstringi getLegacyStartMenuName(const tstringi &i_shortcutName);

// create / remove-if-empty the start menu "Applet" folder
void createStartMenuAppletDir();
void removeStartMenuAppletDirIfEmpty();

// get start up name
tstringi getStartUpName(const tstringi &i_shortcutName);

// get start up name
tstringi getDeskTopName(const tstringi &i_shortcutName);

// create driver service
DWORD createDriverService(const tstringi &i_serviceName);

// remove driver service
DWORD removeDriverService(const tstringi &i_serviceName);

// check whether the named service currently exists (used to distinguish a
// fresh install from an in-place upgrade when deciding rollback actions)
bool driverServiceExists(const tstringi &i_serviceName);

// force-remove a driver name from the keyboard class UpperFilters value,
// independent of DriverManager.exe's own result. Redundant safety net so
// that UpperFilters never retains a reference to an uninstalled/failed driver.
bool forceRemoveUpperFiltersEntry(const tstringi &i_driverName);

// check operating system
bool checkOs(SetupFile::OS i_os);

// install files
bool installFiles(const SetupFile::Data *i_setupFiles,
				  size_t i_setupFilesSize, u_int32 i_flags,
				  const tstringi &i_srcDir, const tstringi &i_destDir, bool bDoDriver, bool bDoNotDot);

// remove files from src
bool removeSrcFiles(const SetupFile::Data *i_setupFiles,
					size_t i_setupFilesSize, u_int32 i_flags,
					const tstringi &i_srcDir);

// remove files
void removeFiles(const SetupFile::Data *i_setupFiles,
				 size_t i_setupFilesSize, u_int32 i_flags,
				 const tstringi &i_destDir);

// uninstall step1
int uninstallStep1(const _TCHAR *i_uninstallOption);

// uninstall step2
// (after this function, we cannot use any resource)
void uninstallStep2(const _TCHAR *i_argByStep1);

// disable WOW64 file system redirection
BOOL disableWow64FsRedir(PVOID *oldValue);

// revert WOW64 file system redirection
BOOL revertWow64FsRedir(PVOID oldValue);

// Do ngen.exe and Check
void dongen(LPCTSTR i_pathLink);
bool checkDotNet();

#if defined(_WINNT)
// get last captured DriverManager output (stdout+stderr)
tstringi getDriverManagerLastOutput();

// temporary diagnostic log (%TEMP%\nodoka_setup_debug.log) for the setup.exe/
// setup64.exe/setup_arm64.exe handoff chain and driver install (2026-09-21,
// ARM64 bring-up). Best-effort, silently ignored on failure.
void appendSetupDebugLog(const _TCHAR *i_line);
#endif

} // namespace Installer

#endif // _INSTALLER_H
