# digital sign to all bin	###############################################################

# User-mode binaries: SigRemover applied before re-signing.
# Note: cts4nodoka64.dll is not built (x64 Cirque SDK unavailable), so excluded.
TARGET_BIN	= ..\Win32\Release\nodoka.exe		\
		..\Win32\Release\nodoka_hil.exe		\
		..\Win32\Release\nodoka_limit.exe	\
		..\Win32\Release\nodoka.dll			\
		..\x64\Release\nodoka64.exe			\
		..\x64\Release\nodoka64_nua.exe		\
		..\x64\Release\nodoka64_hil.exe		\
		..\x64\Release\nodoka64_limit.exe	\
		..\x64\Release\nodoka64.dll			\
		..\Win32\Sample\nodoka.exe			\
		..\Win32\Sample\nodoka_hil.exe		\
		..\Win32\Sample\nodoka_limit.exe	\
		..\x64\Sample\nodoka64.exe			\
		..\x64\Sample\nodoka64_nua.exe		\
		..\x64\Sample\nodoka64_hil.exe		\
		..\x64\Sample\nodoka64_limit.exe	\
		..\Win32\Release\setup.exe			\
		..\x64\Release\setup64.exe			\
		..\ARM64\Release\setup_arm64.exe	\
		..\ARM64\Release\nodoka_arm64.dll	\
		..\ARM64\Release\nodoka_helper_arm64.exe	\
		..\Win32\Release\nshell.exe			\
		..\x64\Release\nshell64.exe			\
		..\Win32\Release\gamepad.dll		\
		..\x64\Release\gamepad64.dll		\
		..\Win32\Release\nodoka_helper.exe	\
		..\distrib\files\GuiEdit.exe		\
		..\distrib\files\dotnet_starter.exe	\
		..\sirius_sdk\sirius_hook_for_nodoka_x86.dll	\
		..\sirius_sdk\sirius_hook_for_nodoka_x64.dll	\
		..\sirius_sdk\sirius_hook_for_nodoka_arm64.dll	\
		..\Win32\ats4nodoka\ats4nodoka.dll	\
		..\x64\ats4nodoka\ats4nodoka64.dll	\
		..\Win32\cts4nodoka\cts4nodoka.dll	\
		..\Win32\sts4nodoka\sts4nodoka.dll	\
		..\x64\sts4nodoka\sts4nodoka64.dll	\
		..\Win32\Release\DriverManager.exe	\
		..\x64\Release\DriverManager.exe	\
		..\ARM64\Release\DriverManager_arm64.exe	\
		..\tools\nexpress\Win32\Release\nexpress.exe

# Driver files: sign directly, no SigRemover.
# (inf2cat runs in d\d.x64 WDK build; .cat already has correct hashes)
#
# WHQL-signed drivers: put sys\inf\cat\pdb of a WHQL-signed driver in ..\whql\ (flat,
# under the shipped names below). When ..\whql\<name>.sys exists, distrib.mak takes that
# driver from there and it is NOT signed here (it already carries the Microsoft signature).
# Drivers without a WHQL copy are built normally and EV-signed here.
#   nodokadx86    : Win32 nodokad   (Win32\Release\d)
#   nodokad       : x64   nodokad   (x64\Release\d.x64)
#   nodokad2      : x64   nodokad2  (x64\Release\d2.x64)
#   nodokad2arm64 : ARM64 nodokad2  (ARM64\Release\d2.arm64)
WHQL_DIR	= ..\whql

TARGET_SYS	=
!if !EXIST($(WHQL_DIR)\nodokadx86.sys)
TARGET_SYS	= $(TARGET_SYS) ..\Win32\Release\d\nodokad.sys ..\Win32\Release\d\nodokad.cat
!endif
!if !EXIST($(WHQL_DIR)\nodokad.sys)
TARGET_SYS	= $(TARGET_SYS) ..\x64\Release\d.x64\nodokad.sys ..\x64\Release\d.x64\nodokad.cat
!endif
!if !EXIST($(WHQL_DIR)\nodokad2.sys)
TARGET_SYS	= $(TARGET_SYS) ..\x64\Release\d2.x64\nodokad2.sys ..\x64\Release\d2.x64\nodokad2.cat
!endif
!if !EXIST($(WHQL_DIR)\nodokad2arm64.sys)
TARGET_SYS	= $(TARGET_SYS) ..\ARM64\Release\d2.arm64\nodokad2.sys ..\ARM64\Release\d2.arm64\nodokad2.cat
!endif



# tools		###############################################################

SIGNTOOL	= "C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\signtool.exe"
SIGREMOVER	= "C:\Users\applet\Documents\GitHub\nodoka\nodoka\tools\SigRemover.exe"

# rules		###############################################################

# "all" must be the first target so nmake builds it by default
# Driver .sys/.cat (TARGET_SYS) now ship unsigned from their own project build
# (DriverSign SignMode=Off on Release configs, TestSign kept for Debug-only local
# dev/debugging) and get the real "Applet LLC" EV signature here, same as TARGET_BIN.
all: remove_sig
		@echo [d.sign] signing start
		-$(SIGNTOOL) sign /v /a /n "Applet LLC" /tr http://timestamp.globalsign.com/tsa/r45standard /td sha256 /fd sha256 /ph $(TARGET_BIN)
!if "$(TARGET_SYS)" != ""
		-$(SIGNTOOL) sign /v /a /n "Applet LLC" /tr http://timestamp.globalsign.com/tsa/r45standard /td sha256 /fd sha256 /ph $(TARGET_SYS)
!else
		@echo [d.sign] all drivers are WHQL-signed (..\whql): no driver signing
!endif
		@echo [d.sign] signing done

# Remove existing signatures from user-mode binaries.
# Three separate for-loops avoid cmd.exe misinterpreting ")" in "(NoSig)"
# as the closing paren of a do-block (a known cmd.exe parser quirk).
#   Loop 1: run SigRemover on each file  -> creates "foo (NoSig).ext"
#   Loop 2: delete original where NoSig copy exists
#   Loop 3: rename NoSig copy back to original name
remove_sig:
		@echo [d.sign] remove_sig start
		-for %%f in ($(TARGET_BIN)) do $(SIGREMOVER) -i "%%f"
		-for %%f in ($(TARGET_BIN)) do if exist "%%~dpnf (NoSig)%%~xf" del "%%f"
		-for %%f in ($(TARGET_BIN)) do if exist "%%~dpnf (NoSig)%%~xf" move "%%~dpnf (NoSig)%%~xf" "%%~dpnf%%~xf"
		@echo [d.sign] remove_sig done
