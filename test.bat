@echo off
setlocal
if exist "%SystemDrive%\msys64\ucrt64\bin\g++.exe" set "PATH=%SystemDrive%\msys64\ucrt64\bin;%PATH%"
cd /d "%~dp0"
call build.bat
if errorlevel 1 exit /b 1
g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -finput-charset=UTF-8 -fexec-charset=UTF-8 ^
 tests/check.cpp scripts/FixtureZip.cpp -lz -o build/check.exe
if errorlevel 1 exit /b 1
build\check.exe
exit /b %errorlevel%
