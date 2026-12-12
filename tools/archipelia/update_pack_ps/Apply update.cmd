@echo off
rem Applies this update pack to a Triforce game folder: drop the folder on this file, or give it as the argument, or type it.
rem Add -DryRun to only list what would change.
setlocal
set "KP_GAME="
set "KP_DRY="
pushd "%~dp0"
for %%A in (%*) do call :arg "%%~A"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Apply update.ps1" %KP_DRY%
set "KP_RC=%ERRORLEVEL%"
popd
echo.
pause
exit /b %KP_RC%

:arg
if /i "%~1"=="-DryRun" (set "KP_DRY=-DryRun") else (set "KP_GAME=%~1")
exit /b 0
