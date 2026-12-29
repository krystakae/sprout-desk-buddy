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

if "%choice%"=="2" (
    powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\test_local.ps1" -FlashCube
) else (
    powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\test_local.ps1"
)

if errorlevel 1 (
    echo.
    echo Something went wrong. Check the message above.
    pause
)
