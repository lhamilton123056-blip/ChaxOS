@echo off
rem Compila y prueba el modulo process/ (PCB) y el proyecto completo en Windows.
rem Haz doble clic o ejecutalo desde la terminal. Necesita g++ (MinGW / MSYS2) en el PATH.
setlocal
cd /d "%~dp0"

set FUENTES=LinkedList.cpp PidQueue.cpp ProcessRegistry.cpp MiniJson.cpp PcbFiles.cpp Pcb.cpp
set OTROS=..\cpu\SchedulerRR.cpp ..\memory\MemoryManager.cpp
set OPCIONES=-std=c++17 -Wall -Wextra -Wpedantic -I. -Itools -I..

echo [1/7] Compilando pruebas de la lista enlazada...
g++ %OPCIONES% %FUENTES% tests\test_linked_list.cpp -o test_linked_list.exe
if errorlevel 1 goto error

echo [2/7] Compilando pruebas del registro de procesos...
g++ %OPCIONES% %FUENTES% tests\test_process_registry.cpp -o test_process_registry.exe
if errorlevel 1 goto error

echo [3/7] Compilando pruebas del PCB...
g++ %OPCIONES% %FUENTES% tests\test_pcb.cpp -o test_pcb.exe
if errorlevel 1 goto error

echo [4/7] Compilando prueba de integracion (PCB + CPU + memoria)...
g++ %OPCIONES% %FUENTES% %OTROS% ..\tests\test_integration.cpp -o test_integracion.exe
if errorlevel 1 goto error

echo [5/7] Compilando el programa completo (main.cpp)...
g++ %OPCIONES% %FUENTES% %OTROS% ..\main.cpp -o chaxos.exe
if errorlevel 1 goto error

echo [6/7] Corriendo pruebas...
test_linked_list.exe
if errorlevel 1 goto error
test_process_registry.exe
if errorlevel 1 goto error
test_pcb.exe
if errorlevel 1 goto error
test_integracion.exe
if errorlevel 1 goto error

echo.
echo [7/7] Corriendo la simulacion completa (quantum 3)...
chaxos.exe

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
