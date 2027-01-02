@echo off
setlocal
set "GAME=%~dp0build\TT-Contrarreloj-SPU\src-local\Tourist Trophy.exe"
if not defined TT_DISC set "TT_DISC=%~dp0Tourist Trophy TRRS.iso"
"%GAME%" %*
