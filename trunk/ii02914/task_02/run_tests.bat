@echo off
setlocal
pushd "%~dp0" || exit /b 1
call build.bat tests
if errorlevel 1 goto failed
echo [3/3] Running Google Test...
ctest --test-dir build -C Release --no-tests=error --output-on-failure --output-junit test_report.xml -O "%CD%\test_report.txt"
if errorlevel 1 goto failed
echo Tests passed. Reports: test_report.txt and build\test_report.xml
set "rc=0"
goto end
:failed
echo Tests or build failed. See the messages above.
set "rc=1"
:end
popd
if /i not "%~1"=="--no-pause" pause
exit /b %rc%
