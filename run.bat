@echo off
setlocal
if exist "%SystemDrive%\msys64\ucrt64\bin\g++.exe" set "PATH=%SystemDrive%\msys64\ucrt64\bin;%PATH%"
cd /d "%~dp0"
call build.bat
if errorlevel 1 exit /b 1
build\shell.exe %*
exit /b %errorlevel%
