@echo off
cd /d "%~dp0"

if not exist cinema.exe (
    echo Run build.bat first.
    pause
    exit /b 1
)

cinema.exe 8088 --open
pause
