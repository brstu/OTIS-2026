@echo off
setlocal
echo =================================================
echo   Compiling project and Google Test suite...
echo =================================================

if not exist build mkdir build
cd build

where mingw32-make >nul 2>&1
if %errorlevel% equ 0 (
    echo [INFO] MinGW detected. Configuring with MinGW Makefiles...
    cmake ../src -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
    if %errorlevel% neq 0 goto :fail

    cmake --build .
    if %errorlevel% neq 0 goto :fail

    echo =================================================
    echo   Running Google Test via CTest...
    echo =================================================
    ctest -V --output-junit test_report.xml
    if %errorlevel% neq 0 goto :fail
) else (
    echo [INFO] Configuring with default CMake generator...
    cmake ../src
    if %errorlevel% neq 0 goto :fail

    cmake --build . --config Debug
    if %errorlevel% neq 0 goto :fail

    echo =================================================
    echo   Running Google Test via CTest...
    echo =================================================
    ctest -C Debug -V --output-junit test_report.xml
    if %errorlevel% neq 0 goto :fail
)

echo =================================================
echo   All tests PASSED! Report: build\test_report.xml
echo =================================================
cd ..
pause
exit /b 0

:fail
echo [ERROR] Build or tests failed!
cd ..
pause
exit /b 1