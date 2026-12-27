@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not exist "tools\TraceCore.ps1" exit /b 2
if not exist "src\recompiler\core_menu.txt" exit /b 2
if not defined TT_DISC set "TT_DISC=%CD%\Tourist Trophy TRRS.iso"
if not exist "%TT_DISC%" (
    echo No se encuentra la ISO. Revisa TT_DISC.
    exit /b 3
)
if not defined VSCMD_VER call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not defined VSCMD_VER exit /b 4
for %%T in (cmake ninja clang++ pwsh) do (
    where %%T >nul 2>nul || (
        echo Falta %%T en PATH.
        exit /b 5
    )
)
if /i "%~1"=="--check" (
    echo Entorno local disponible. No se ha compilado ni ejecutado el juego.
    exit /b 0
)
if not "%~1"=="" exit /b 6
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release -DTT_FAST_TRACE=ON || exit /b 1
pwsh -NoProfile -File "tools\TraceCore.ps1"
set "rc=%ERRORLEVEL%"
if exist "build\trace.log" findstr /i /c:"untranslated PC" /c:"fault " /c:"CORE GIF" /c:"CORE video" /c:"PDISTR transferred" /c:"CORE mapped" "build\trace.log"
exit /b %rc%
