@echo off
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1"
set "code=%errorlevel%"
if not "%code%"=="0" echo Installation did not finish. See the error above.
pause
exit /b %code%

