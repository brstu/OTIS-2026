@echo off
echo =======================================
echo  [STEP 1/3] Building and testing...
echo =======================================
if not exist build mkdir build
cd build
cmake ../src -G "Visual Studio 17 2022" -A x64
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configure failed!
    cd ..
    pause
    exit /b %ERRORLEVEL%
)
cmake --build . --config Debug
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    cd ..
    pause
    exit /b %ERRORLEVEL%
)
ctest --output-on-failure -C Debug
cd ..

echo =======================================
echo  [STEP 2/3] Generating Doxygen docs...
echo =======================================
where doxygen >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    doxygen Doxyfile
    echo [OK] Doxygen HTML generated in doc\html
) else (
    echo [WARNING] Doxygen not found. Install: choco install doxygen
)

echo =======================================
echo  [STEP 3/3] Running visualization...
echo =======================================
if exist result_task3.csv (
    python plot_pid.py result_task3.csv
) else (
    echo [WARNING] result_task3.csv not found. Run program first.
)

echo =======================================
echo  DONE.
echo =======================================
pause