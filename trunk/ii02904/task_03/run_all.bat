@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"

echo ======================================
echo [1/5] Configure and build
echo ======================================
if not exist build mkdir build
cd build
cmake -S .. -B . -G "MinGW Makefiles"
if errorlevel 1 goto :error
cmake --build . --parallel
if errorlevel 1 goto :error

echo ======================================
echo [2/5] Run GoogleTest through CTest
echo ======================================
ctest --output-on-failure
if errorlevel 1 goto :error

echo ======================================
echo [3/5] Generate Doxygen documentation
echo ======================================
cd ..
doxygen Doxyfile
if errorlevel 1 goto :error

echo ======================================
echo [4/5] Run simulation from config.ini
echo ======================================
build\src\ii02904_task_03.exe --config config.ini
if errorlevel 1 goto :error

echo ======================================
echo [5/5] Generate plot
echo ======================================
set "PLOT_EXIT="
set "PLOT_PYTHON=python"
python --version >nul 2>&1
if errorlevel 1 (
    py -3 --version >nul 2>&1
    if errorlevel 1 (
        echo Python 3 was not found. Install Python 3 and add it to PATH.
        set "PLOT_EXIT=4"
        goto :plot_finished
    )
    set "PLOT_PYTHON=py -3"
)

if not exist ".venv\Scripts\python.exe" (
    %PLOT_PYTHON% -m venv .venv
    if errorlevel 1 (
        echo Could not create the local Python environment.
        set "PLOT_EXIT=4"
        goto :plot_finished
    )
)

".venv\Scripts\python.exe" -c "import matplotlib" >nul 2>&1
if errorlevel 1 (
    echo Installing plotting dependencies from requirements.txt...
    ".venv\Scripts\python.exe" -m pip install -r requirements.txt
    if errorlevel 1 (
        echo Could not install matplotlib. Check your internet connection and try:
        echo   .venv\Scripts\python.exe -m pip install -r requirements.txt
        set "PLOT_EXIT=2"
        goto :plot_finished
    )
)

".venv\Scripts\python.exe" plot.py
set "PLOT_EXIT=%ERRORLEVEL%"

:plot_finished
if "%PLOT_EXIT%"=="2" echo PNG generation skipped because matplotlib could not be installed.
if "%PLOT_EXIT%"=="3" echo PNG generation skipped because simulation data is unavailable.
if "%PLOT_EXIT%"=="4" echo PNG generation skipped. See the Python setup message above.
if not "%PLOT_EXIT%"=="0" if not "%PLOT_EXIT%"=="2" if not "%PLOT_EXIT%"=="3" if not "%PLOT_EXIT%"=="4" goto :error

echo ======================================
echo Completed successfully
echo ======================================
set "PNG_PATH=%CD%\doc\transition.png"
set "HTML_PATH=%CD%\doc\html\index.html"

if "%PLOT_EXIT%"=="0" (
    if exist "%PNG_PATH%" (
        echo PNG saved to: "%PNG_PATH%"
        start "" "%PNG_PATH%"
    ) else (
        echo PNG not generated: "%PNG_PATH%"
    )
) else (
    echo PNG not generated in this run.
)

if exist "%HTML_PATH%" (
    echo HTML saved to: "%HTML_PATH%"
    start "" "%HTML_PATH%"
) else (
    echo HTML was not created: "%HTML_PATH%"
)

pause
exit /b 0

:error
echo ======================================
echo Build or test failed
echo ======================================
pause
exit /b 1
