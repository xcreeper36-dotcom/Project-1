@echo off
cd /d "%~dp0.."
call run.bat --vfs build/fixtures/minimal.zip --script examples/stage3.txt
