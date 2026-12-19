@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "rc=1"
if not exist "build\bin\task_03_ii02914.exe" call run_all.bat --no-pause
if not exist "build\bin\task_03_ii02914.exe" goto end
cmake --build build --target task_03_ii02914 --config Release --parallel 4
if errorlevel 1 goto end
"build\bin\task_03_ii02914.exe"
if errorlevel 1 goto end
start "" "%CD%\plot.svg"
set "rc=0"
:end
popd
pause
exit /b %rc%
