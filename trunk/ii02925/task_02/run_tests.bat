@echo off
echo =================================================
echo   Compiling project and Google Test suite...
echo =================================================

if not exist build mkdir build
cd build

cmake ../src
if %errorlevel% neq 0 (
    echo [ERROR] CMake configuration failed!
    cd ..
    pause
    exit /b 1
)

cmake --build . --config Debug
if %errorlevel% neq 0 (
    echo [ERROR] Build failed!
    cd ..
    pause
    exit /b 1
)

echo =================================================
echo   Running Google Test via CTest...
echo =================================================

ctest -C Debug -V --output-junit test_report.xml
if %errorlevel% neq 0 (
    echo [ERROR] Some unit tests failed!
    cd ..
    pause
    exit /b 1
)

echo =================================================
echo   All tests PASSED! Report: build\test_report.xml
echo =================================================
cd ..
pause