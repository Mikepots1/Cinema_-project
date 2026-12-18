@echo off
cd /d "%~dp0"

set "CINEMA_COMPILER=g++"
if exist "C:\msys64\ucrt64\bin\g++.exe" (
    set "CINEMA_COMPILER=C:\msys64\ucrt64\bin\g++.exe"
)

"%CINEMA_COMPILER%" -std=c++17 -O2 -static ^
    src\main.cpp ^
    src\movies.cpp ^
    src\cinema.cpp ^
    src\bookings.cpp ^
    src\utils.cpp ^
    src\pages.cpp ^
    src\routes.cpp ^
    src\server.cpp ^
    -o cinema.exe -lws2_32 -lshell32

if errorlevel 1 (
    echo Build failed. Check the compiler and README.md.
) else (
    echo Build complete. Run start.bat.
)
pause
