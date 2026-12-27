@echo off
setlocal
title Tourist Trophy - Prueba visual PAL
cd /d "%~dp0build" || goto missing
if not exist "coretest.exe" goto missing
if not exist "core-local.bin" goto missing
if not defined TT_DISC set "TT_DISC=%~dp0Tourist Trophy TRRS.iso"
if not exist "%TT_DISC%" goto disc
echo Tourist Trophy PAL - Prueba visual del arranque
echo Espera mientras carga. La pantalla puede quedarse negra unos segundos.
echo Pulsa Esc en la ventana del juego para salir.
set "mode=--live"
if /i "%~1"=="--test" set "mode=--live-test"
coretest.exe %mode% <"core-local.bin" >nul 2>"prueba-visual.log"
if not errorlevel 1 exit /b 0
echo No se pudo completar la prueba. Consulta build\prueba-visual.log.
goto fail
:missing
echo Faltan build\coretest.exe o build\core-local.bin.
goto fail
:disc
echo No se encuentra la ISO. Comprueba la ruta "%TT_DISC%".
:fail
if /i not "%~1"=="--test" pause
exit /b 1
