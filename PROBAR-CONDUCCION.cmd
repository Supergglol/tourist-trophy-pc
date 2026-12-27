@echo off
setlocal
cd /d "%~dp0" || exit /b 1
tasklist /fi "imagename eq coretest.exe" /nh | findstr /i "coretest.exe" >nul && (
    echo Ya hay una prueba abierta.
    exit /b 2
)
set "TT_TEST_ALTERNATE="
set "TT_VU_TRACE="
set "TT_PAD_SEQUENCE=1"
set "TT_TIMINGS=1"
set "TT_CAPTURE_PAL=1"
set "TT_TRACE_WINDOW=1"
set "TT_TEST_FLIPS=2110"
set "TT_LOCAL_STEPS=150"
call REANUDAR-TT.cmd
if errorlevel 1 exit /b 1
findstr /c:"Test pad 1934 0" build\trace.log >nul || exit /b 2
findstr /c:"CORE capture limit 2110" build\trace.log || exit /b 3
exit /b 0
