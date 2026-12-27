@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "BUILD_DIR=%CD%\build"
set "REPORT_DIR=%CD%\reports"
set "LOG_DIR=%CD%\build\logs"

title OTIS-2026 - Task 02

cls
echo.
echo  +----------------------------------------------------------+
echo  ^|                    OTIS-2026 / TASK 02                   ^|
echo  ^|              BUILD  ^|  TESTS  ^|  COVERAGE                 ^|
echo  +----------------------------------------------------------+
echo.

call :check_tool cmake "CMake"
if errorlevel 1 goto :failed
call :check_tool g++ "MinGW g++"
if errorlevel 1 goto :failed
call :check_tool gcov "gcov"
if errorlevel 1 goto :failed
call :check_tool gcovr "gcovr"
if errorlevel 1 goto :failed

if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
if exist "%REPORT_DIR%" rmdir /s /q "%REPORT_DIR%"
mkdir "%LOG_DIR%" 2>nul
mkdir "%REPORT_DIR%" 2>nul

call :stage "1/4" "CONFIGURATION"
cmake -S . -B "%BUILD_DIR%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON -DFETCH_GTEST=ON > "%LOG_DIR%\configure.log" 2>&1
if errorlevel 1 (
    echo  [FAIL] CMake configuration. See build\logs\configure.log
    type "%LOG_DIR%\configure.log"
    goto :failed
)
echo  [ OK ] CMake configuration completed.

call :stage "2/4" "COMPILATION"
cmake --build "%BUILD_DIR%" --parallel > "%LOG_DIR%\build.log" 2>&1
if errorlevel 1 (
    echo  [FAIL] Compilation. See build\logs\build.log
    type "%LOG_DIR%\build.log"
    goto :failed
)
echo  [ OK ] Application and test targets compiled.

call :stage "3/4" "GOOGLE TEST"
ctest --test-dir "%BUILD_DIR%" --output-on-failure
if errorlevel 1 goto :failed

call :stage "4/4" "CODE COVERAGE"
rem gcovr stores source paths relative to the project root. The suffix filter
rem includes task_01 sources and StabilityAnalyzer.cpp despite Windows paths.
gcovr --root "%CD%\.." --filter ".*(task_01/src/.*|StabilityAnalyzer\.cpp)$" --exclude ".*task_02/src/main\.cpp$" --txt --print-summary --sort-percentage "%BUILD_DIR%"
if errorlevel 1 (
    echo  [FAIL] Coverage calculation. Check compiler/gcov versions.
    goto :failed
)

echo.
echo  [REPORTS] Creating HTML and XML reports...
gcovr --root "%CD%\.." --filter ".*(task_01/src/.*|StabilityAnalyzer\.cpp)$" --exclude ".*task_02/src/main\.cpp$" --html-details "%REPORT_DIR%\coverage.html" "%BUILD_DIR%" > "%LOG_DIR%\html.log" 2>&1
if errorlevel 1 (
    type "%LOG_DIR%\html.log"
    goto :failed
)
gcovr --root "%CD%\.." --filter ".*(task_01/src/.*|StabilityAnalyzer\.cpp)$" --exclude ".*task_02/src/main\.cpp$" --xml-pretty --xml "%REPORT_DIR%\coverage.xml" "%BUILD_DIR%" > "%LOG_DIR%\xml.log" 2>&1
if errorlevel 1 (
    type "%LOG_DIR%\xml.log"
    goto :failed
)

echo.
echo  +----------------------------------------------------------+
echo  ^|                    ALL CHECKS PASSED                     ^|
echo  +----------------------------------------------------------+
echo  ^|  Google Test : PASSED                                     ^|
echo  ^|  Coverage    : summary shown above                        ^|
echo  ^|  HTML report : reports\coverage.html                      ^|
echo  ^|  XML report  : reports\coverage.xml                       ^|
echo  ^|  Build logs  : build\logs\                                ^|
echo  +----------------------------------------------------------+
echo.
pause
exit /b 0

:check_tool
where %~1 >nul 2>&1
if errorlevel 1 (
    echo  [ERROR] %~2 was not found in PATH.
    if /I "%~1"=="gcovr" echo          Install it with: py -m pip install gcovr
    exit /b 1
)
exit /b 0

:stage
echo.
echo  +----------------------------------------------------------+
echo  ^|  [%~1]  %~2
echo  +----------------------------------------------------------+
exit /b 0

:failed
echo.
echo  +----------------------------------------------------------+
echo  ^|                       PROCESS FAILED                     ^|
echo  +----------------------------------------------------------+
echo   Review the error above and logs in build\logs\
echo.
pause
exit /b 1
