@echo off
cd /d "%~dp0"

echo =======================================
echo  [STEP 1/4] Building Project...
echo =======================================
if not exist build mkdir build
cd build
cmake .. -G "MinGW Makefiles"
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configure failed!
    exit /b %ERRORLEVEL%
)
cmake --build .
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    exit /b %ERRORLEVEL%
)

echo =======================================
echo  [STEP 2/4] Running Google Test...
echo =======================================
ctest --output-on-failure
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Tests failed!
    exit /b %ERRORLEVEL%
)
cd ..

echo =======================================
echo  [STEP 3/4] Generating Report Plots...
echo =======================================
py -3 plot_results.py

echo =======================================
echo  [STEP 4/4] Generating Doxygen Docs...
echo =======================================
doxygen Doxyfile
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Doxygen failed!
    exit /b %ERRORLEVEL%
)

echo =======================================
echo  All Steps Completed Successfully!
echo =======================================
pause
