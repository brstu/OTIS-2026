@echo off
setlocal
echo =======================================
echo  Compiling project and running tests...
echo =======================================

set TASK_DIR=%~dp0
set SRC_DIR=%TASK_DIR%src
set BUILD_DIR=%TASK_DIR%build

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
cd /d "%BUILD_DIR%"

cmake "%SRC_DIR%" -G "Visual Studio 17 2022" -A x64
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configure failed!
    cd /d "%TASK_DIR%"
    pause
    exit /b %ERRORLEVEL%
)

cmake --build . --config Debug
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    cd /d "%TASK_DIR%"
    pause
    exit /b %ERRORLEVEL%
)

echo =======================================
echo  Running Google Test...
echo =======================================
ctest --output-on-failure -C Debug

echo =======================================
echo  Generating coverage report (OpenCppCoverage)...
echo =======================================
where OpenCppCoverage >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    if exist "%BUILD_DIR%\Debug\test_models.exe" (
        OpenCppCoverage --sources="%SRC_DIR%" --export_type=cobertura:"%BUILD_DIR%\coverage.xml" -- "%BUILD_DIR%\Debug\test_models.exe"
        echo [OK] Coverage XML report: %BUILD_DIR%\coverage.xml
        python "%TASK_DIR%print_coverage.py" "%BUILD_DIR%\coverage.xml"
    ) else (
        echo [WARNING] test_models.exe not found in Debug folder
    )
) else (
    echo [WARNING] OpenCppCoverage not found. Install: winget install OpenCppCoverage.OpenCppCoverage
)

cd /d "%TASK_DIR%"
pause
endlocal