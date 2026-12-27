@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not exist "build\coretest.exe" goto missing
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -File "%~dp0InspectCore.ps1" -Build "%~dp0build" -Window
if errorlevel 1 pause
exit /b
:missing
echo Ejecuta verify.cmd en la carpeta de la ISO para generar la prueba PAL.
pause
exit /b 1

