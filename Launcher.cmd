@echo off
setlocal
cd /d "%~dp0" || exit /b 1
pwsh.exe -NoProfile -File "%~dp0Launcher.ps1" "%~1"
set "result=%errorlevel%"
if "%~1"=="" pause
exit /b %result%
