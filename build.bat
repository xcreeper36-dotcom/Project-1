@echo off
setlocal
if exist "%SystemDrive%\msys64\ucrt64\bin\g++.exe" set "PATH=%SystemDrive%\msys64\ucrt64\bin;%PATH%"
cd /d "%~dp0"
if not exist build mkdir build
g++ -std=c++20 -finput-charset=UTF-8 -fexec-charset=UTF-8 -Wall -Wextra -Wpedantic -Werror ^
 src/main.cpp src/Shell.cpp src/Parser.cpp src/Config.cpp ^
 src/Vfs.cpp src/Zip.cpp src/Commands.cpp src/Mutations.cpp -lz -o build/shell.exe
if errorlevel 1 exit /b 1
g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -finput-charset=UTF-8 -fexec-charset=UTF-8 ^
 scripts/make_fixtures.cpp scripts/FixtureZip.cpp -lz -o build/make_fixtures.exe
if errorlevel 1 exit /b 1
build\make_fixtures.exe
exit /b %errorlevel%
