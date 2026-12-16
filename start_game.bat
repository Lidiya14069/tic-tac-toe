@echo off
cd /d "%~dp0"
if not exist "%~dp0tic_tac_toe.exe" (
    echo Game file not found: tic_tac_toe.exe
    pause
    exit /b 1
)
start "" "%~dp0tic_tac_toe.exe"
