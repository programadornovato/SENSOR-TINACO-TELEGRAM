@echo off
rem probar.bat : comprueba los calculos de nivel.h (no necesita la placa)
setlocal
set "GXX="
for /d %%d in ("C:\xz\esp32cam\data\packages\esp32\tools\esp-x32\*") do set "GXX=%%d\bin\xtensa-esp32-elf-g++.exe"
if not exist "%GXX%" (
    echo [ERROR] Primero ejecuta compilar.bat para instalar el compilador.
    exit /b 1
)
"%GXX%" -std=gnu++2b -Wall -Wno-unused-function -fsyntax-only "%~dp0prueba_nivel.cpp"
if errorlevel 1 (
    echo [ERROR] Fallo una prueba.
    exit /b 1
)
echo Pruebas correctas.
endlocal
