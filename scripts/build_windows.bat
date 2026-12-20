@echo off
setlocal
where gcc >nul 2>nul
if errorlevel 1 (
    echo GCC was not found. Install MinGW-w64 and add its bin folder to PATH.
    exit /b 1
)
if not exist build mkdir build
gcc -std=c11 -Wall -Wextra -O2 src\mini_redis.c -o build\mini-redis.exe -lws2_32
if errorlevel 1 (
    echo Build failed.
    exit /b 1
)
echo Build successful: build\mini-redis.exe
echo Start the server with: build\mini-redis.exe server
endlocal
