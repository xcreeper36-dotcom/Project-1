@echo off
cd /d "%~dp0.."
call run.bat --vfs build/fixtures/nested.zip --script examples/stage5.txt
