@echo off
chcp 65001 > nul
cd /d "%~dp0"

echo ======================================================================
echo  [STEP 1/3] Configuring and Building Project + Unit Tests
echo ======================================================================
if exist build rmdir /s /q build
mkdir build
cd build
cmake -Wno-dev ..
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed!
    cd /d "%~dp0"
    pause
    exit /b %ERRORLEVEL%
)
cmake --build . --config Debug --target task_03_sim run_tests
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    cd /d "%~dp0"
    pause
    exit /b %ERRORLEVEL%
)

echo.
echo ======================================================================
echo  [STEP 2/3] Running Google Test Suite and Generating test_report.txt
echo ======================================================================
if exist Debug\run_tests.exe (
    Debug\run_tests.exe > ..\test_report.txt 2>&1
    set TEST_EXIT=%ERRORLEVEL%
    type ..\test_report.txt
) else (
    run_tests.exe > ..\test_report.txt 2>&1
    set TEST_EXIT=%ERRORLEVEL%
    type ..\test_report.txt
)
cd /d "%~dp0"
if %TEST_EXIT% NEQ 0 (
    echo [ERROR] Unit tests failed! See test_report.txt
    pause
    exit /b %TEST_EXIT%
)

echo.
echo ======================================================================
echo  [STEP 3/3] Generating Doxygen Documentation into doc/html
echo ======================================================================
if not exist doc\html mkdir doc\html
where doxygen >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    doxygen Doxyfile
    if %ERRORLEVEL% NEQ 0 (
        echo [WARNING] Doxygen execution returned an error.
    ) else (
        echo [OK] Doxygen documentation generated in doc\html\index.html
    )
) else (
    echo [INFO] Doxygen not found in PATH, using pre-generated doc\html\index.html
)
type nul > doc\html\.nojekyll

echo.
echo ======================================================================
echo  [DONE] All tasks completed
echo ======================================================================
echo  test report   : test_report.txt
echo  documentation : doc\html\index.html
echo  executable    : build\Debug\task_03_sim.exe
echo  plotter       : gnuplot (plot_pid.gnu)
echo ======================================================================
pause
