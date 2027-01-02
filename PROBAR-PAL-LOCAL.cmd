@echo off
setlocal
set "GAME=%~dp0build\PAL-Preview\Tourist Trophy.exe"
set "DISC=%~dp0Tourist Trophy TRRS.iso"
if not exist "%GAME%" (
    echo No se encuentra la prueba de escritorio en build\PAL-Preview.
    pause
    exit /b 1
)
if /i "%~1"=="--mando" goto mando
if /i "%~1"=="--check" goto check
if not "%~1"=="" set "DISC=%~1"
echo Prueba local. Partida independiente en build\PAL-Preview\PAL-Saves.
echo Elige Espanol con la cruceta y confirma con A. Sin mando usa las flechas y W.
echo Pulsa Start o Intro al aparecer Polyphony Digital. Esc cierra la ventana.
"%GAME%" --iso "%DISC%"
if errorlevel 1 (
    echo No se pudo continuar. Consulta build\PAL-Preview\PAL-Logs.
    pause
    exit /b 1
)
exit /b 0
:mando
"%GAME%" --mando
exit /b %errorlevel%
:check
"%GAME%" --check "%DISC%"
exit /b %errorlevel%
