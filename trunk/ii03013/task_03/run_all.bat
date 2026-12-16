@echo off
setlocal
cd /d "%~dp0"

set "NOPAUSE=0"
if /i "%~1"=="nopause" set "NOPAUSE=1"

echo =======================================
echo  [STEP 1/4] Compiling and Testing...
echo =======================================

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] cmake was not found in PATH.
    goto fail
)

set "PY_CMD="
where python >nul 2>nul && set "PY_CMD=python"
if not defined PY_CMD (
    where py >nul 2>nul && set "PY_CMD=py"
)
if not defined PY_CMD (
    echo [ERROR] Python was not found in PATH ^(needed for the graphs^).
    goto fail
)

set "BUILD_DIR=build"
set "BIN_DIR=build"

set "MINGW_OK=1"
where g++ >nul 2>nul
if errorlevel 1 set "MINGW_OK=0"
where mingw32-make >nul 2>nul
if errorlevel 1 set "MINGW_OK=0"

if "%MINGW_OK%"=="1" (
    echo Compiler: MinGW ^(GCC^)
    cmake -S . -B %BUILD_DIR% -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
    if errorlevel 1 goto build_failed
    cmake --build %BUILD_DIR%
    if errorlevel 1 goto build_failed
) else (
    echo MinGW was not found. Using the default CMake generator ^(Debug^).
    cmake -S . -B %BUILD_DIR%
    if errorlevel 1 goto build_failed
    cmake --build %BUILD_DIR% --config Debug
    if errorlevel 1 goto build_failed
    if exist "%BUILD_DIR%\Debug\unit_tests.exe" set "BIN_DIR=%BUILD_DIR%\Debug"
)

echo.
echo --- Google Test: every test step is printed below ---
"%BIN_DIR%\unit_tests.exe"
if errorlevel 1 (
    echo [ERROR] Unit tests failed!
    goto fail
)

echo.
echo --- CTest summary ---
ctest --test-dir %BUILD_DIR% -C Debug --output-on-failure
if errorlevel 1 (
    echo [ERROR] CTest reported failures!
    goto fail
)

echo.
echo =======================================
echo  [STEP 2/4] Running PID tuning analysis...
echo =======================================
if not exist "doc\data" mkdir "doc\data"
pushd "doc\data"
"%~dp0%BIN_DIR%\task_03_tuning.exe"
set "TUNING_RC=%errorlevel%"
popd
if not "%TUNING_RC%"=="0" (
    echo [ERROR] Tuning analysis failed!
    goto fail
)

echo.
echo =======================================
echo  [STEP 3/4] Building analysis graphs...
echo =======================================
%PY_CMD% src\plot_analysis.py
if errorlevel 1 (
    echo [ERROR] Graph generation failed.
    goto fail
)

echo.
echo =======================================
echo  [STEP 4/4] Generating Doxygen Docs...
echo =======================================
where doxygen >nul 2>nul
if errorlevel 1 (
    echo [ERROR] doxygen was not found in PATH.
    goto fail
)
doxygen Doxyfile
if errorlevel 1 (
    echo [ERROR] Doxygen generation failed!
    goto fail
)

echo.
echo =======================================
echo  Starting interactive simulation...
echo =======================================
"%BIN_DIR%\task_03.exe" interactive

echo.
echo =======================================
echo  Execution Finished Successfully!
echo =======================================
if "%NOPAUSE%"=="0" pause
exit /b 0

:build_failed
echo [ERROR] Build failed!
:fail
echo.
echo =======================================
echo  run_all.bat stopped because of an error
echo =======================================
if "%NOPAUSE%"=="0" pause
exit /b 1