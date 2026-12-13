@echo off
rem Compila y prueba el PCB en Windows. Haz doble clic o ejecutalo desde la terminal.
rem Necesita g++ (MinGW / MSYS2) instalado y en el PATH.
setlocal
cd /d "%~dp0"

set FUENTES=src\LinkedList.cpp src\PidQueue.cpp src\ProcessRegistry.cpp src\MiniJson.cpp src\PcbFiles.cpp src\Pcb.cpp
set OPCIONES=-std=c++17 -Wall -Wextra -Wpedantic -Isrc -Itools

echo [1/5] Compilando pruebas de la lista...
g++ %OPCIONES% %FUENTES% tests\test_lista.cpp -o test_lista.exe
if errorlevel 1 goto error

echo [2/5] Compilando pruebas del PCB...
g++ %OPCIONES% %FUENTES% tests\test_pcb.cpp -o test_pcb.exe
if errorlevel 1 goto error

echo [3/5] Compilando el ejemplo...
g++ %OPCIONES% %FUENTES% examples\ejemplo.cpp -o ejemplo.exe
if errorlevel 1 goto error

echo [4/5] Corriendo pruebas...
test_lista.exe
if errorlevel 1 goto error
test_pcb.exe
if errorlevel 1 goto error

echo.
echo [5/5] Corriendo la simulacion de ejemplo (quantum 3)...
ejemplo.exe

echo.
echo Todo salio bien.
pause
goto fin

:error
echo.
echo ERROR: algo fallo. Revisa los mensajes de arriba.
pause
exit /b 1

:fin
endlocal
