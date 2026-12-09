@echo off
rem ======================================================================
rem  run_program.bat - build and run the interactive PID simulation.
rem  The program writes pid_result.csv into this folder; if Python with
rem  matplotlib is available, plot.py then draws graph.png.
rem ======================================================================
setlocal
cd /d "%~dp0"

set BUILD_DIR=build
set PROGRAM_EXE=%BUILD_DIR%\src\ii02926_task_03.exe

echo =======================================
echo  [1/3] Building the program...
echo =======================================
where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] cmake not found in PATH.
    goto :fail
)
if not exist "%BUILD_DIR%\CMakeCache.txt" (
    cmake -S . -B %BUILD_DIR% -G "MinGW Makefiles"
    if errorlevel 1 (
        echo [ERROR] CMake configuration failed!
        goto :fail
    )
)
cmake --build %BUILD_DIR% --target ii02926_task_03
if errorlevel 1 (
    echo [ERROR] Build failed!
    goto :fail
)

echo.
echo =======================================
echo  [2/3] Running the simulation...
echo =======================================
if exist pid_result.csv del pid_result.csv
"%PROGRAM_EXE%"
if errorlevel 1 (
    echo [ERROR] Program finished with an error.
    goto :fail
)

echo.
echo =======================================
echo  [3/3] Drawing the graph...
echo =======================================
if not exist pid_result.csv (
    echo No pid_result.csv - simulation was cancelled, nothing to plot.
    goto :done
)
where python >nul 2>nul
if errorlevel 1 (
    echo Python not found - graph skipped. Install Python and matplotlib.
    goto :done
)
python plot.py pid_result.csv graph.png
if errorlevel 1 (
    echo Graph was not drawn. Install matplotlib: pip install matplotlib
)

:done
endlocal
pause
exit /b 0

:fail
endlocal
pause
exit /b 1
