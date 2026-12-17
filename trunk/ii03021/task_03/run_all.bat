@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"

echo =======================================
echo  [STEP 1/4] Compiling project...
echo =======================================
if not exist build mkdir build
cd build
cmake ../src -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed!
    exit /b %ERRORLEVEL%
)
cmake --build .
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    exit /b %ERRORLEVEL%
)

echo =======================================
echo  [STEP 2/4] Running unit tests...
echo =======================================
ctest --output-on-failure --verbose
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Tests failed!
    exit /b %ERRORLEVEL%
)
cd ..

echo =======================================
echo  [STEP 3/4] Generating Doxygen Docs...
echo =======================================
doxygen Doxyfile
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Doxygen generation failed!
    exit /b %ERRORLEVEL%
)

echo =======================================
echo  [STEP 4/4] Running simulations and plotting...
echo =======================================
if not exist results mkdir results
build\pid_sim.exe --plant linear --mode A --n 60 --sp 20 --y0 5 --csv results\demo_modeA.csv --plot results\demo_modeA.html
build\pid_sim.exe --plant nonlinear --mode B --eps 0.01 --sp 20 --y0 5 --csv results\demo_modeB.csv --plot results\demo_modeB.html --no-open --quiet
python scripts\plot_results.py build\pid_sim.exe
if %ERRORLEVEL% NEQ 0 (
    echo [WARNING] Plotting skipped: python with matplotlib is required.
)

echo =======================================
echo  Execution Finished Successfully!
echo =======================================
pause
