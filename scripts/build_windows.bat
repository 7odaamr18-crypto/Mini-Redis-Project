@echo off
setlocal
cd /d "%~dp0\.."

where gcc >nul 2>nul
if errorlevel 1 (
    echo GCC was not found. Install MinGW-w64 and add its bin folder to PATH.
    pause
    exit /b 1
)

if not exist build mkdir build

echo [1/2] Building MINI server and terminal client...
gcc src\main.c -o build\mini.exe -Wall -Wextra -lws2_32
if errorlevel 1 goto compile_error

echo [2/2] Building MINI graphical interface...
gcc src\gui.c -o build\mini_gui.exe -Wall -Wextra -lws2_32 -mwindows
if errorlevel 1 goto compile_error

echo.
echo Build successful.
echo Start server: build\mini.exe server
echo Start GUI:    build\mini_gui.exe
echo.
exit /b 0

:compile_error
echo.
echo Compilation failed. Check the error messages above.
pause
exit /b 1
