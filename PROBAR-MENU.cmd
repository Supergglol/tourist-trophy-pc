@echo off
setlocal
cd /d "%~dp0" || exit /b 1
set "TT_AUTO_MENU=1"
set "TT_BIKE_SWEEP="
set "TT_REPLAY_FLIP="
set "TT_TRACE_WINDOW="
echo Arranque PAL en espanol, sin guardar. Espera al menu principal.
echo Mando Xbox: cruceta para elegir y A para confirmar. Esc para salir.
call ".\PROBAR-AVANCE.cmd"
exit /b %errorlevel%
