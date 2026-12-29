@echo off
pushd "%~dp0" || (echo Cannot access the package folder. & pause & exit /b 1)
powershell.exe -NoProfile -ExecutionPolicy Bypass -File ".\install.ps1"
set "result=%errorlevel%"
popd
if not "%result%"=="0" echo Installation failed. See the error above.
pause
exit /b %result%
