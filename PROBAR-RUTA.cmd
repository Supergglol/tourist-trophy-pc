@echo off
setlocal
cd /d "%~dp0" || exit /b 1
pwsh.exe -NoProfile -File tools\Start-ArcadeRoute.ps1
if errorlevel 1 pause
