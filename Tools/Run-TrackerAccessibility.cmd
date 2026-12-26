@echo off
setlocal
REM Test-only, interactive; no execution policy changes.
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -File "%~dp0Read-TrackerAccessibility.ps1"
set "MCST_EXIT=%ERRORLEVEL%"
echo.
echo Tracker research tool exited with code %MCST_EXIT%.
pause
exit /b %MCST_EXIT%
