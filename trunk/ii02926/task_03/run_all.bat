@echo off
rem ======================================================================
rem  run_all.bat - full cycle for task_03 (ii02926): build, tests, docs.
rem  Run from anywhere: the script switches to its own folder.
rem  Add the argument "nopause" to skip the final pause (for automation).
rem  Requires: CMake, MinGW (g++, mingw32-make), git and Internet access on
rem  the first run (GoogleTest is downloaded), Doxygen.
rem ======================================================================
setlocal
cd /d "%~dp0"

set BUILD_DIR=build
set TESTS_EXE=%BUILD_DIR%\test\ii02926_task_03_tests.exe

echo =======================================
echo  [STEP 1/4] Configuring and building...
echo =======================================
where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] cmake not found in PATH.
    goto :fail
)
cmake -S . -B %BUILD_DIR% -G "MinGW Makefiles"
if errorlevel 1 (
    echo [ERROR] CMake configuration failed!
    goto :fail
)
cmake --build %BUILD_DIR%
if errorlevel 1 (
    echo [ERROR] Build failed!
    goto :fail
)

echo.
echo =======================================
echo  [STEP 2/4] Running unit tests...
echo =======================================
if not exist "%TESTS_EXE%" (
    echo [ERROR] %TESTS_EXE% was not built.
    goto :fail
)
rem Direct run shows every test case (RUN / OK lines) in the console.
"%TESTS_EXE%"
if errorlevel 1 (
    echo [ERROR] Unit tests failed!
    goto :fail
)
echo.
echo --- CTest summary ---
pushd %BUILD_DIR%
ctest --output-on-failure
set CTEST_RESULT=%ERRORLEVEL%
popd
if not "%CTEST_RESULT%"=="0" (
    echo [ERROR] CTest reported failures!
    goto :fail
)

echo.
echo =======================================
echo  [STEP 3/4] Generating Doxygen docs...
echo =======================================
where doxygen >nul 2>nul
if errorlevel 1 (
    echo [ERROR] doxygen not found in PATH.
    goto :fail
)
doxygen Doxyfile
if errorlevel 1 (
    echo [ERROR] Doxygen generation failed!
    goto :fail
)
rem GitHub Pages must not run Jekyll over doc\html.
type nul > doc\html\.nojekyll
echo Documentation: doc\html\index.html

echo.
echo =======================================
echo  [STEP 4/4] Execution finished successfully!
echo =======================================
endlocal
if /i not "%~1"=="nopause" pause
exit /b 0

:fail
echo.
echo =======================================
echo  FAILED. See the messages above.
echo =======================================
endlocal
if /i not "%~1"=="nopause" pause
exit /b 1
