@echo off
setlocal
cd /d "%~dp0" || exit /b 1
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -File "%~dp0Launcher.ps1" "%~1"
set "result=%errorlevel%"
if "%~1"=="" pause
exit /b %result%
