@echo off
setlocal enabledelayedexpansion

rem 本机 MinGW 不在 PATH 中，这里显式补上；其他机器则使用 PATH 里的 g++
set "MINGW_BIN=C:\Users\Lin\mingw32\bin"
if exist "%MINGW_BIN%\g++.exe" set "PATH=%MINGW_BIN%;%PATH%"
if exist "%MINGW_BIN%\g++.exe" set "CXX=%MINGW_BIN%\g++.exe"
if not defined CXX set "CXX=g++"

if not exist "bin" mkdir "bin"

set "SOURCES="
for /r "src" %%f in (*.cpp) do set "SOURCES=!SOURCES! "%%f""

"%CXX%" -std=c++17 -finput-charset=UTF-8 -fexec-charset=UTF-8 -O2 -Wall -Wextra -static -static-libgcc -static-libstdc++ ^
    -Iinclude !SOURCES! -o bin\sms.exe

if errorlevel 1 (
    echo.
    echo 编译失败。
    pause
    exit /b 1
)

echo 编译成功：bin\sms.exe
