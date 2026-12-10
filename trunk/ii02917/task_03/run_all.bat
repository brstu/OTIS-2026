@echo off
chcp 65001 >nul
setlocal

set "TASK03_DIR=%~dp0"
set "BUILD_DIR=%TASK03_DIR%build_local"
set "CSV_OUT=%BUILD_DIR%\sim_output.csv"
set "PNG_OUT=%TASK03_DIR%doc\transient_temperatures.png"

echo =======================================
echo  [STEP 1/4] Compiling and Testing...
echo =======================================
cmake -S "%TASK03_DIR%src" -B "%BUILD_DIR%"
if errorlevel 1 (
    echo [ERROR] CMake configure failed!
    exit /b 1
)

cmake --build "%BUILD_DIR%" --target ii02917_task03_tests ii02917_task03_app --config Release
if errorlevel 1 (
    echo [ERROR] Build failed!
    exit /b 1
)

if exist "%BUILD_DIR%\Release\ii02917_task03_tests.exe" (
    "%BUILD_DIR%\Release\ii02917_task03_tests.exe"
) else (
    ctest --test-dir "%BUILD_DIR%" -C Release --output-on-failure
)
if errorlevel 1 (
    echo [ERROR] Tests failed!
    exit /b 1
)

echo =======================================
echo  [STEP 2/4] Running Simulation and Plot...
echo =======================================
if exist "%CSV_OUT%" del /f /q "%CSV_OUT%"

set "APP=%BUILD_DIR%\Release\ii02917_task03_app.exe"
if not exist "%APP%" set "APP=%BUILD_DIR%\ii02917_task03_app.exe"

"%APP%" "%CSV_OUT%" "%TASK03_DIR%plot_results.py" "%PNG_OUT%"
if errorlevel 1 (
    echo [ERROR] Simulation failed!
    exit /b 1
)

if exist "%CSV_OUT%" (
    if exist "%TASK03_DIR%plot_results.py" (
        python "%TASK03_DIR%plot_results.py" "%CSV_OUT%" "%PNG_OUT%"
    ) else (
        echo [WARN] plot_results.py not found in %TASK03_DIR%.
    )
) else (
    echo [WARN] CSV file not found at %CSV_OUT%.
    echo        Specify build_local\sim_output.csv when prompted for CSV path to build the plot.
)

echo =======================================
echo  [STEP 3/4] Generating Doxygen Docs...
echo =======================================
where doxygen >nul 2>nul
if errorlevel 1 (
    echo [WARN] doxygen not found in PATH. Skipping documentation generation.
    goto after_doxygen
)

if not exist "%TASK03_DIR%doc\html" mkdir "%TASK03_DIR%doc\html"

pushd "%TASK03_DIR%doc"
doxygen Doxyfile
set "DOX_ERR=%ERRORLEVEL%"
popd

if not "%DOX_ERR%"=="0" (
    echo [ERROR] Doxygen generation failed!
    exit /b %DOX_ERR%
)

if not exist "%TASK03_DIR%doc\html\.nojekyll" type nul > "%TASK03_DIR%doc\html\.nojekyll"

:after_doxygen
echo =======================================
echo  [STEP 4/4] Execution Finished Successfully!
echo =======================================
echo Documentation: doc/html/index.html
echo Plot:          doc/transient_temperatures.png
endlocal