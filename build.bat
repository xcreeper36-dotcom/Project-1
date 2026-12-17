@echo off
setlocal
if exist "%SystemDrive%\msys64\ucrt64\bin\g++.exe" set "PATH=%SystemDrive%\msys64\ucrt64\bin;%PATH%"
cd /d "%~dp0"
if not exist build mkdir build
g++ -std=c++20 -finput-charset=UTF-8 -fexec-charset=UTF-8 -Wall -Wextra -Wpedantic -Werror ^
 src/main.cpp src/Shell.cpp src/Parser.cpp src/Config.cpp ^
 -o build/shell.exe
exit /b %errorlevel%
