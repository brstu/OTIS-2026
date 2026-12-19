@echo off
setlocal
cd /d "%~dp0"
title Task 03: PID - Build / Test / Docs / Run / Plot

REM ============================================================
REM  ФЛАГИ НАСТРОЙКИ (1 = включить, 0 = выключить)
REM ============================================================
set "RUN_SIMULATION=1"   REM 1 = запускать ii02901_task03.exe после сборки
set "OPEN_CSV=1"         REM 1 = открывать results.csv программой по умолчанию
set "RUN_PLOT=1"         REM 1 = запускать plot.py (окно matplotlib)
set "STRICT_DOXYGEN=0"   REM 1 = считать ошибку doxygen падением всего скрипта

REM  Файлы
set "CSV_FILE=results.csv"
set "PLOT_SCRIPT=plot.py"
set "PLOT_IMAGE=pid_results.png"

REM  При необходимости можно задать Python вручную, например:
REM  set "PYTHON_EXE=C:\msys64\ucrt64\bin\python.exe"
set "PYTHON_EXE="

set "DOXYGEN_FAILED=0"

echo =======================================
echo  [STEP 1/6] Configuring and Building...
echo =======================================
where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] cmake not found in PATH.
    goto :error
)
if not exist build mkdir build
pushd build
cmake ..\src -G "MinGW Makefiles"
if errorlevel 1 goto :error
cmake --build .
if errorlevel 1 goto :error
popd

echo =======================================
echo  [STEP 2/6] Running Google Tests...
echo =======================================
pushd build
ctest --output-on-failure
if errorlevel 1 goto :error
popd

echo =======================================
echo  [STEP 3/6] Generating Doxygen Docs...
echo =======================================
where doxygen >nul 2>nul
if errorlevel 1 (
    echo [WARNING] doxygen not found in PATH. Skipping docs.
    set "DOXYGEN_FAILED=1"
    goto :step4
)
if not exist Doxyfile (
    echo [WARNING] Doxyfile not found. Skipping docs.
    set "DOXYGEN_FAILED=1"
    goto :step4
)
doxygen Doxyfile
if errorlevel 1 (
    echo [WARNING] Doxygen generation failed.
    set "DOXYGEN_FAILED=1"
    if "%STRICT_DOXYGEN%"=="1" goto :error
)

:step4
echo =======================================
echo  [STEP 4/6] Running simulation...
echo =======================================
if "%RUN_SIMULATION%"=="0" (
    echo [INFO] Simulation skipped by flag.
    goto :step5
)
if not exist "build\ii02901_task03.exe" (
    echo [ERROR] Executable not found: build\ii02901_task03.exe
    goto :error
)
echo Launching build\ii02901_task03.exe ...
echo Results will be saved to %CSV_FILE%
echo.
build\ii02901_task03.exe
if errorlevel 1 (
    echo [ERROR] Simulation failed.
    goto :error
)

:step5
echo =======================================
echo  [STEP 5/6] Opening %CSV_FILE% ...
echo =======================================
if "%OPEN_CSV%"=="0" (
    echo [INFO] CSV opening skipped by flag.
    goto :step6
)
if not exist "%CSV_FILE%" (
    echo [WARNING] %CSV_FILE% not found. Skipping.
    goto :step6
)
start "" "%CSV_FILE%"

:step6
echo =======================================
echo  [STEP 6/6] Running %PLOT_SCRIPT% ...
echo =======================================
if "%RUN_PLOT%"=="0" (
    echo [INFO] Plot skipped by flag.
    goto :summary
)
if not exist "%PLOT_SCRIPT%" (
    echo [WARNING] %PLOT_SCRIPT% not found. Skipping.
    goto :summary
)
if not exist "%CSV_FILE%" (
    echo [WARNING] %CSV_FILE% not found, plot needs it. Skipping.
    goto :summary
)

if not defined PYTHON_EXE (
    where py >nul 2>nul && set "PYTHON_EXE=py"
)
if not defined PYTHON_EXE (
    where python >nul 2>nul && set "PYTHON_EXE=python"
)
if not defined PYTHON_EXE (
    where python3 >nul 2>nul && set "PYTHON_EXE=python3"
)
if not defined PYTHON_EXE (
    echo [WARNING] Python not found in PATH. Skipping plot.
    goto :summary
)

echo Using Python: %PYTHON_EXE%
%PYTHON_EXE% %PLOT_SCRIPT%
if errorlevel 1 (
    echo [ERROR] plot.py failed. See message above.
    echo Hint: KeyError 'Input' means plot.py is the OLD Task-01 version.
    goto :summary
)

REM  Если хочешь, чтобы после закрытия окна matplotlib автоматически
REM  открывался ещё и сохранённый PNG-график, сними комментарий:
REM  if exist "%PLOT_IMAGE%" start "" "%PLOT_IMAGE%"

:summary
echo =======================================
echo  SUMMARY
echo =======================================
if "%DOXYGEN_FAILED%"=="1" (
    echo  [!] Doxygen docs NOT generated - fix Doxygen installation.
) else (
    echo  [OK] Docs: doc\html
)
if exist "%CSV_FILE%"  echo  [OK] CSV:  %CSV_FILE%
if exist "%PLOT_IMAGE%" echo  [OK] Plot: %PLOT_IMAGE%
echo =======================================
echo  ALL DONE
echo =======================================
pause
exit /b 0

:error
popd >nul 2>nul
echo.
echo =======================================
echo  BUILD FAILED. See message above.
echo =======================================
pause
exit /b 1