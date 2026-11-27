@echo off
setlocal enabledelayedexpansion

:: ============================================================
::  MiniOS-ESP32 - build.bat  (ejecutar desde "ESP-IDF 5.5 CMD")
::  Uso:  build [all|clean|flash|monitor|run]
:: ============================================================
set PORT=COM22
set BAUD=460800

set CC=xtensa-esp32-elf-gcc
set SIZE=xtensa-esp32-elf-size
set ESPTOOL=python -m esptool

set CFLAGS=-mabi=call0 -mlongcalls -O2 -g -Wall -Wextra -std=gnu11 -ffreestanding -nostdlib -fno-builtin -fno-stack-protector -fno-branch-count-reg -fno-tree-loop-distribute-patterns -ffunction-sections -fdata-sections -Ikernel -Isched -Imem -Isync -Idrivers -Ishell -fno-strict-aliasing -Idemo
set ASFLAGS=-mabi=call0 -mlongcalls
set LDFLAGS=-T linker/esp32_baremetal.ld -nostdlib -Wl,--gc-sections -Wl,-Map=build/kernel.map

set ASM_SRC=boot\startup.S boot\vectors.S kernel\context.S
set C_SRC=main\main.c kernel\kernel.c kernel\task.c kernel\syscall.c kernel\klib.c sched\scheduler.c sched\round_robin.c sched\priority.c mem\heap.c mem\stack.c sync\semaphore.c sync\mutex.c sync\queue.c drivers\soc.c drivers\gpio.c drivers\uart.c drivers\timer.c shell\shell.c demo\tasks.c

if "%1"=="trace"   set ASFLAGS=%ASFLAGS% -DASM_TRACE
if "%1"=="clean"   goto do_clean
if "%1"=="flash"   goto do_flash
if "%1"=="monitor" goto do_monitor
if "%1"=="run"     goto do_run

:do_build
where %CC% >nul 2>&1
if errorlevel 1 (
    echo ERROR: no encuentro %CC%. Abre "ESP-IDF 5.5 CMD" o ejecuta %%IDF_PATH%%\export.bat
    exit /b 1
)
if not exist build mkdir build
set OBJS=

echo [1/3] Ensamblando...
for %%f in (%ASM_SRC%) do (
    echo   AS  %%f
    %CC% %ASFLAGS% -c %%f -o build\%%~nf.o || exit /b 1
    set OBJS=!OBJS! build\%%~nf.o
)

echo [2/3] Compilando C...
for %%f in (%C_SRC%) do (
    echo   CC  %%f
    %CC% %CFLAGS% -c %%f -o build\%%~nf.o || exit /b 1
    set OBJS=!OBJS! build\%%~nf.o
)

echo [3/3] Enlazando y generando imagen...
%CC% !OBJS! %LDFLAGS% -o build\kernel.elf || exit /b 1
%SIZE% build\kernel.elf
%ESPTOOL% --chip esp32 elf2image --flash_mode dio --flash_freq 40m --flash_size 4MB -o build\kernel.bin build\kernel.elf || exit /b 1
echo.
echo Compilacion exitosa: build\kernel.bin
exit /b 0

:do_clean
if exist build rmdir /s /q build
echo Limpieza completada.
exit /b 0

:do_flash
%ESPTOOL% --chip esp32 --port %PORT% --baud %BAUD% write_flash -z 0x1000 build\kernel.bin
exit /b %errorlevel%

:do_monitor
python -m serial.tools.miniterm --eol CRLF %PORT% 115200
exit /b 0

:do_run
call "%~f0" || exit /b 1
call "%~f0" flash || exit /b 1
call "%~f0" monitor
exit /b 0
