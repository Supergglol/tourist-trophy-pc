@echo off
setlocal
cd /d "%~dp0" || exit /b 1
title Tourist Trophy PAL - Prueba local
if not defined TT_DISC set "TT_DISC=%CD%\Tourist Trophy TRRS.iso"
set "TT_TIMINGS=1"
set "TT_PRESENT=1"
set "TT_AUDIO_TEST="
set "TT_TEST_FLIPS="
set "TT_PAD_SEQUENCE="
set "TT_AUTO_MENU="
set "TT_AUTO_ARCADE="
set "TT_AUTO_TSUKUBA="
set "TT_AUTO_FUJI="
set "TT_AUTO_MOTEGI="
set "TT_AUTO_ROUTE="
if /i "%~1"=="--ruta" (
    set "TT_AUTO_ARCADE=1"
    set "TT_AUTO_ROUTE=1"
)
if /i "%~1"=="--auto-motegi" (
    set "TT_AUTO_ARCADE=1"
    set "TT_AUTO_MOTEGI=1"
)
if /i "%~1"=="--arcade" set "TT_AUTO_ARCADE=1"
if /i "%~1"=="--tsukuba" (
    set "TT_AUTO_ARCADE=1"
    set "TT_AUTO_TSUKUBA=1"
)
if /i "%~1"=="--auto-fuji" (
    set "TT_AUTO_ARCADE=1"
    set "TT_AUTO_FUJI=1"
)
set "TT_LOCAL_STEPS="
set "TT_TEST_DBC="
set "TT_TEST_ALTERNATE="
set "TT_CAPTURE_PAL="
powershell.exe -NoProfile -Command "if(Get-Process coretest -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq [IO.Path]::GetFullPath('build\coretest.exe') }) { exit 1 }"
if errorlevel 1 (
    echo Ya se esta ejecutando esta copia de Tourist Trophy.
    exit /b 3
)
if /i "%~1"=="--test" goto test
if /i "%~1"=="--fuji" (
    set "TT_TEST_ALTERNATE=1"
    goto test
)
if defined TT_AUTO_FUJI (
    echo Fuji Speedway 2005 con Yamaha TW225E 05. Toma el mando al cargar el circuito.
    echo Prueba experimental. Esc para salir.
    goto live
)
if defined TT_AUTO_TSUKUBA (
    echo Tsukuba con Honda FTR 05. Toma el mando al comenzar la carga del circuito.
    echo Prueba experimental. Esc para salir.
    goto live
)
if defined TT_AUTO_ROUTE goto handoff
if defined TT_AUTO_MOTEGI goto handoff
if defined TT_AUTO_ARCADE (
    echo Se pulsaran los botones hasta Arcade 1 contra 1 en espanol, sin guardar.
    echo Toma el mando al aparecer Seleccionar circuito. Esc para salir.
    goto live
)
echo Mando Xbox: cruceta para elegir, A para confirmar y Esc para salir.
echo Para probar sin guardar: Aceptar, despues Derecha e Iniciar.
echo Pulsa START al aparecer Polyphony Digital. Prueba en desarrollo.
echo Menu principal: cruceta arriba y abajo, A para seleccionar.
goto live
:handoff
echo Seleccion automatica. Toma el mando durante la carga y confirma con A. Esc para salir.
:live
call "%CD%\PROBAR-TT.cmd"
exit /b %errorlevel%
:test
set "TT_PAD_SEQUENCE=1"
set "TT_CAPTURE_PAL=1"
set "TT_TEST_FLIPS=1830"
call "%CD%\PROBAR-TT.cmd" --test
if errorlevel 1 exit /b 1
findstr /c:"CORE capture limit 1830" "build\prueba-visual.log" || exit /b 2
if defined TT_TEST_ALTERNATE (
    findstr /c:"Test pad 1390 8" "build\prueba-visual.log" >nul || exit /b 2
    findstr /c:"Test pad 1620 8" "build\prueba-visual.log" >nul || exit /b 2
    findstr /c:"CORE lookup menu/ttya0004" "build\prueba-visual.log" >nul || exit /b 2
) else (
    findstr /c:"CORE lookup menu/ttho0008" "build\prueba-visual.log" >nul || exit /b 2
)
findstr /c:"CORE lookup menu/pdi_0013" "build\prueba-visual.log" >nul || exit /b 2
findstr /c:"Test pad 1760 4096" "build\prueba-visual.log" >nul || exit /b 2
findstr /c:"Test pad 1660 4096" "build\prueba-visual.log" >nul || exit /b 2
findstr /c:"CORE lookup ES/CourseRoot.gpb" "build\prueba-visual.log" >nul || exit /b 2
findstr /c:"CORE lookup ES/CapacityRoot.gpb" "build\prueba-visual.log" >nul || exit /b 2
findstr /c:"Test pad 1150 2" "build\prueba-visual.log" >nul || exit /b 2
findstr /c:"Test pad 1175 1" "build\prueba-visual.log" >nul || exit /b 2
findstr /c:"Test pad 1200 4096" "build\prueba-visual.log" >nul || exit /b 2
findstr /c:"Test pad 1204 0" "build\prueba-visual.log" >nul || exit /b 2
findstr /c:"CORE lookup spanish_StrDB.sdb" "build\prueba-visual.log" || exit /b 2
findstr /c:"CORE lookup ES/ConfirmDialog.gpb" "build\prueba-visual.log" >nul || exit /b 2
exit /b 0
