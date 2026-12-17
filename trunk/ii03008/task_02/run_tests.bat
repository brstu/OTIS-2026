@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"

if exist build rmdir /s /q build
cmake -S . -B build -DENABLE_COVERAGE=ON
if errorlevel 1 exit /b 1

cmake --build build --config Release
if errorlevel 1 exit /b 1

ctest --test-dir build -C Release --output-on-failure > build\test_results.txt
type build\test_results.txt
if errorlevel 1 exit /b 1

set "PYTHON=py"
where py >nul 2>nul
if errorlevel 1 (
    set "PYTHON=python"
    where python >nul 2>nul
    if errorlevel 1 (
        echo ERROR: Python was not found. Install Python to update the coverage report.
        exit /b 1
    )
)

set "GCOVR=gcovr"
where gcovr >nul 2>nul
if errorlevel 1 (
    %PYTHON% -m gcovr --version >nul 2>nul
    if errorlevel 1 (
        echo ERROR: gcovr was not found. Install it with: %PYTHON% -m pip install gcovr
        exit /b 1
    )
    set "GCOVR=%PYTHON% -m gcovr"
)

echo  Generating coverage report...
%GCOVR% -r . --object-directory build --html-details -o build\coverage.html --exclude ".*_deps.*" --exclude ".*main[.]cpp$" --exclude ".*[.]h$"
if errorlevel 1 exit /b 1

%GCOVR% -r . --object-directory build --json build\coverage.json --exclude ".*_deps.*" --exclude ".*main[.]cpp$" --exclude ".*[.]h$"
if errorlevel 1 exit /b 1

echo Tests completed successfully. Detailed output: build\test_results.txt
echo Coverage report: build\coverage.html
%PYTHON% update_coverage_report.py
if errorlevel 1 exit /b 1

endlocal