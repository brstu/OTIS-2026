@echo off
setlocal EnableExtensions
chcp 65001 >nul

rem ====================================================================
rem  run_tests.bat - Lab 2: build, run unit tests, generate reports
rem
rem  Usage:   run_tests.bat            (pause + open HTML coverage at the end)
rem           run_tests.bat nopause    (no pause, for automated runs)
rem
rem  Requires in PATH: CMake, MinGW-w64 (g++, mingw32-make), Python (py or python)
rem  Output (folder build\):
rem     test_report.xml    - Google Test report (JUnit-style XML)
rem     coverage.txt       - coverage table (gcovr)
rem     coverage.html      - detailed HTML coverage report (gcovr)
rem ====================================================================

rem Always work from the folder where this file lives (task_02 root)
cd /d "%~dp0"
set "EXIT_CODE=0"
set "TESTS_RC=1"

where cmake >nul 2>&1
if errorlevel 1 goto :err_cmake

echo =======================================
echo  [1/4] Configuring project (CMake)
echo =======================================
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON
if errorlevel 1 goto :err_config

echo.
echo =======================================
echo  [2/4] Compiling project
echo =======================================
cmake --build build
if errorlevel 1 goto :err_build

echo.
echo =======================================
echo  [3/4] Running Google Test
echo =======================================
del /s /q "build\*.gcda" >nul 2>&1
if exist "build\test_report.xml" del /q "build\test_report.xml"
build\unit_tests.exe --gtest_output=xml:build\test_report.xml
set "TESTS_RC=%errorlevel%"

echo.
echo =======================================
echo  [4/4] Code coverage (gcovr)
echo =======================================
where py >nul 2>&1
if errorlevel 1 (set "PY=python") else (set "PY=py")

%PY% -m gcovr --version >nul 2>&1
if errorlevel 1 %PY% -m pip install gcovr
if errorlevel 1 goto :err_gcovr

rem gcovr filters are resolved from the current folder, so run it from trunk\ii0xxyy
pushd ..
%PY% -m gcovr -r . --object-directory task_02\build --filter "task_01/src/" --filter "task_02/src/" --exclude "task_02/src/main.cpp" --txt task_02\build\coverage.txt --html-details task_02\build\coverage.html --print-summary
set "COV_RC=%errorlevel%"
popd

if exist "build\coverage.txt" type "build\coverage.txt"

echo.
echo =======================================
echo  Reports: build\test_report.xml, build\coverage.txt, build\coverage.html
echo =======================================
if "%TESTS_RC%"=="0" goto :tests_ok
echo  RESULT: SOME TESTS FAILED
set "EXIT_CODE=1"
goto :end

:tests_ok
echo  RESULT: ALL TESTS PASSED
goto :end

:err_cmake
echo [ERROR] cmake was not found in PATH.
set "EXIT_CODE=1"
goto :end

:err_config
echo [ERROR] CMake configuration failed.
set "EXIT_CODE=1"
goto :end

:err_build
echo [ERROR] Build failed.
set "EXIT_CODE=1"
goto :end

:err_gcovr
echo [ERROR] gcovr is not available and could not be installed (pip install gcovr).
set "EXIT_CODE=1"
goto :end

:end
if /i "%~1"=="nopause" exit /b %EXIT_CODE%
if exist "build\coverage.html" start "" "build\coverage.html"
pause
exit /b %EXIT_CODE%
