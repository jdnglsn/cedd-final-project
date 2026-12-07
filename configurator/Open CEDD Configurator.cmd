@echo off
setlocal
if not exist "%~dp0CEDD-Configurator.ps1" (
    echo CEDD-Configurator.ps1 is missing. Extract the full repository ZIP and keep both files together.
    pause
    exit /b 1
)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -STA -ExecutionPolicy RemoteSigned -File "%~dp0CEDD-Configurator.ps1"
if errorlevel 1 (
    echo.
    echo The configurator could not start. See the error above and the setup guide in README.md.
    pause
    exit /b 1
)
