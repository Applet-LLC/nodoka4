@echo off
call "K:\BuildEnv\SetupBuildEnv.cmd" amd64
if errorlevel 1 exit /b 1
msbuild /t:rebuild /p:Platform=x64 "%~dp0d2.x64.vcxproj"
if errorlevel 1 exit /b 1
