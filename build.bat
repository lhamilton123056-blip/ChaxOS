@echo off
REM ChaxOS - compilacion en Windows con g++ (MinGW/MSYS2). Sin CMake ni make.
REM   build.bat         compila chaxos.exe
REM   build.bat test    compila y corre todas las pruebas
setlocal
cd /d "%~dp0"

set FLAGS=-std=c++17 -Wall -Wextra -Icommon -Icpu -Iprocess -Imemory -Ifilesystem -I.
set COMMON=common\MiniJson.cpp common\PcbFiles.cpp common\PidQueue.cpp
set CPU=cpu\RoundRobin.cpp
set PROC=process\LinkedList.cpp process\ProcessRegistry.cpp process\Pcb.cpp
set MEM=memory\MemoryManager.cpp memory\Mmu.cpp
set FSYS=filesystem\FileSystem.cpp
set ALL=%COMMON% %CPU% %PROC% %MEM% %FSYS% Simulator.cpp

if /i "%1"=="test" goto tests

echo Compilando chaxos.exe ...
g++ %FLAGS% main.cpp %ALL% -o chaxos.exe
if errorlevel 1 exit /b 1
echo Listo: chaxos.exe
exit /b 0

:tests
call :t test_lista        process\tests\test_lista.cpp         "%COMMON% %PROC% %CPU%"
if errorlevel 1 exit /b 1
call :t test_pcb          process\tests\test_pcb.cpp           "%COMMON% %PROC% %CPU%"
if errorlevel 1 exit /b 1
call :t test_round_robin  cpu\tests\test_round_robin.cpp       "%COMMON% %CPU%"
if errorlevel 1 exit /b 1
call :t test_memory       memory\tests\test_memory.cpp         "%COMMON% %MEM%"
if errorlevel 1 exit /b 1
call :t test_memory_manager      memory\tests\test_memory_manager.cpp       "memory\MemoryManager.cpp"
if errorlevel 1 exit /b 1
call :t test_memory_manager_json memory\tests\test_memory_manager_json.cpp  "memory\MemoryManager.cpp"
if errorlevel 1 exit /b 1
call :t test_filesystem   filesystem\tests\test_filesystem.cpp "%COMMON% %FSYS%"
if errorlevel 1 exit /b 1
call :t test_integration  tests\test_integration.cpp           "%ALL%"
if errorlevel 1 exit /b 1
echo.
echo Todas las pruebas pasaron.
exit /b 0

:t
echo.
echo === %1 ===
g++ %FLAGS% -Iprocess\tests\stubs %2 %~3 -o %1.exe
if errorlevel 1 exit /b 1
%1.exe
if errorlevel 1 exit /b 1
exit /b 0
