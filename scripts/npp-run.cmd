@echo off
setlocal
if "%~1"=="" (
    echo Usage: npp-run.cmd path\to\program.npp
    echo.
    pause
    exit /b 2
)
"%~dp0npp.exe" run "%~1"
set "NPP_EXIT=%ERRORLEVEL%"
echo(
echo N++ finished with exit code %NPP_EXIT%.
echo(
pause
exit /b %NPP_EXIT%
