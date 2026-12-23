@echo off
set "PATH=C:\msys64\ucrt64\bin;C:\msys64\mingw64\bin;C:\mingw64\bin;C:\MinGW\bin;%PATH%"

echo [1/4] Cleaning build...
if exist build rmdir /s /q build

echo [2/4] Building tests...
cmake -B build -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=g++ -DCMAKE_C_COMPILER=gcc
if errorlevel 1 goto :err

cmake --build build -j
if errorlevel 1 goto :err

echo [3/4] Running unit tests...
.\build\run_unit_tests.exe --gtest_print_time=1 --gtest_output="xml:test_report.xml"
if errorlevel 1 goto :err

echo [4/4] Generating gcovr HTML report...
if exist coverage_report rmdir /s /q coverage_report
mkdir coverage_report
gcovr -r .. --gcov-executable "llvm-cov gcov" --filter ".*task_0[12]/src/.*" --exclude ".*main\.cpp" --exclude-branches-by-pattern ".*" --html-details coverage_report/index.html --print-summary
if exist "coverage_report\index.html" start "" "coverage_report\index.html"

echo DONE!
pause
exit /b 0

:err
echo BUILD OR TEST ERROR!
pause
exit /b 1