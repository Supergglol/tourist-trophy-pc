@echo off
echo Seleccion automatica de Motegi West y Suzuki. Conduce con el mando tras la seleccion.
call "%~dp0PROBAR-AVANCE.cmd" --auto-motegi
exit /b %errorlevel%
