@echo off
setlocal
if not exist "%~dp0notice.exe" goto missing
if not exist "%~dp0Notice.ps1" goto missing
if not exist "%~dp0Vista.ps1" goto missing
cd /d "%~dp0" || exit /b 1
set "disc=%~1"
if not defined disc if exist "Tourist Trophy TRRS.iso" set "disc=Tourist Trophy TRRS.iso"
if not defined disc if exist "..\..\Tourist Trophy TRRS.iso" set "disc=..\..\Tourist Trophy TRRS.iso"
if not defined disc (
 echo Arrastra tu ISO PAL sobre Ver-Tourist-Trophy.cmd
 goto fail
)
7z e -aoa "%disc%" SCES_533.72 || goto fail
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -File "%~dp0Notice.ps1" || goto fail
"%~dp0notice.exe" || goto fail
set "TT_VIEW_TEST="
if /i "%~2"=="--test" set "TT_VIEW_TEST=1"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -STA -File "%~dp0Vista.ps1" || goto fail
exit /b 0
:missing
echo Faltan archivos. Extrae todo el ZIP en una carpeta y conserva notice.exe, Notice.ps1 y Vista.ps1 junto al CMD.
goto stop
:fail
echo No se pudo obtener el aviso. Comprueba 7-Zip y la ISO PAL SCES_533.72.
:stop
if /i not "%~2"=="--test" pause
exit /b 1



