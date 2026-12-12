@echo off
rem Puts this game folder back to the version before the newest update that was not yet undone.
setlocal
pushd "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0_previous\go-back.ps1"
set "KP_RC=%ERRORLEVEL%"
popd
echo.
pause
exit /b %KP_RC%
