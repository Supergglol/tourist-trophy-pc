@echo off
setlocal
set "GAME=%~dp0build\TT-Contrarreloj-Audio\src-local\Tourist Trophy.exe"
if not exist "%GAME%" (
    echo No se encuentra la compilacion local de Contrarreloj.
    pause
    exit /b 1
)
if "%~1"=="" (
    if not defined TT_DISC set "TT_DISC=%~dp0Tourist Trophy TRRS.iso"
    "%GAME%"
) else (
    "%GAME%" "%~1"
)
