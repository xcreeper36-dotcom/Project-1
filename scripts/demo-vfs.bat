@echo off
cd /d "%~dp0.."
for %%n in (minimal files nested) do (
    call run.bat --vfs build/fixtures/%%n.zip --script examples/stage3.txt
    if errorlevel 1 exit /b 1
)
