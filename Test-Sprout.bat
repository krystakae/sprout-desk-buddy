@echo off
title Test Sprout Locally
echo.
echo ==========================================
echo   Sprout Desk Buddy - Local Test Launcher
echo ==========================================
echo.
echo   [1] Test Desktop App only (instant)
echo   [2] Build and Flash Cube + Test Desktop App
echo.
set "choice=1"
set /p "choice=Pick 1 or 2 [default 1]: "

if "%choice%"=="2" goto :flash_cube
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\test_local.ps1"
goto :check_err

:flash_cube
echo.
echo   Which hardware firmware version do you want to flash?
echo     [1] Standard (Stock Cube - no beeper / no accelerometer)
echo     [2] Modded   (With Beeper + MPU-6050 Accelerometer)
echo.
set "hwchoice=1"
set /p "hwchoice=Pick 1 or 2 [default 1]: "

if "%hwchoice%"=="2" goto :flash_sensors
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\test_local.ps1" -FlashCube -Variant standard
goto :check_err

:flash_sensors
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\test_local.ps1" -FlashCube -Variant sensors

:check_err
if errorlevel 1 (
    echo.
    echo Something went wrong. Check the message above.
    pause
)
