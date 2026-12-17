@echo off
cd /d "%~dp0.."
call run.bat --vfs examples/sample.zip --script examples/stage2.txt
