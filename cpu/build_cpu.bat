@echo off
setlocal
cd /d "%~dp0\.."

echo [1/2] Compilando pruebas de Round Robin...
g++ -std=c++17 -Wall -Wextra -pedantic -Icpu\tests\support -I. cpu\SchedulerRR.cpp cpu\tests\test_scheduler_rr.cpp -o cpu\tests\test_scheduler_rr.exe
if errorlevel 1 (
    echo ERROR: no se pudieron compilar las pruebas.
    exit /b 1
)

echo [2/2] Ejecutando pruebas...
cpu\tests\test_scheduler_rr.exe
if errorlevel 1 exit /b 1

echo.
echo Compilacion y pruebas completadas.
endlocal
