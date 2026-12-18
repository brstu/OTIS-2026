@echo off
chcp 65001 >nul
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"
title OTIS lab 3 - build, tests, plots and Doxygen (ii02922)

rem ============================================================
rem  Laboratory work No.3, variant 11
rem  Savko Nikita, group II-29 (ii02922)
rem  Full local pipeline: CMake configure -> build -> Google Test
rem  -> demo simulation + matplotlib plots -> Doxygen HTML docs.
rem
rem  Optional arguments:
rem    --no-pause   do not wait for a key press at the end
rem    --no-open    do not open the generated HTML docs in a browser
rem ============================================================

set "BUILD_DIR=build"
set "BUILD_TYPE=Release"
set "PAUSE_AT_END=1"
set "OPEN_DOCS=1"

:parse_args
if "%~1"=="" goto :args_done
if /i "%~1"=="--no-pause" set "PAUSE_AT_END=0"
if /i "%~1"=="--no-open" set "OPEN_DOCS=0"
if /i "%~1"=="--help" goto :usage
if /i "%~1"=="-h" goto :usage
echo [WARNING] Unknown argument: %~1
shift
goto :parse_args

:usage
echo Usage: run_all.bat [--no-pause] [--no-open]
exit /b 0

:args_done
echo ============================================================
echo  Laboratory work No.3, variant 11
echo  Savko Nikita, group II-29 (ii02922)
echo  Build + Google Test + demo plots + Doxygen documentation
echo ============================================================
echo.

rem ------------------------------------------------------------
rem  Optional portable toolchain inside the project.
rem ------------------------------------------------------------
if exist ".tools\mingw64\bin\" set "PATH=%~dp0.tools\mingw64\bin;%PATH%"
if exist ".tools\cmake\bin\" set "PATH=%~dp0.tools\cmake\bin;%PATH%"

rem ------------------------------------------------------------
rem  MinGW installed outside PATH (common locations).
rem ------------------------------------------------------------
set "MINGW_BIN="
for %%D in (
    "%LOCALAPPDATA%\Programs\mingw64\bin"
    "C:\msys64\ucrt64\bin"
    "C:\msys64\mingw64\bin"
    "C:\mingw64\bin"
    "C:\ProgramData\mingw64\mingw64\bin"
    "C:\Program Files\mingw64\bin"
) do (
    if not defined MINGW_BIN if exist "%%~D\g++.exe" set "MINGW_BIN=%%~D"
)
if defined MINGW_BIN set "PATH=%MINGW_BIN%;%PATH%"

rem ------------------------------------------------------------
rem  Locate CMake: PATH -> Visual Studio -> .tools -> python -m cmake
rem ------------------------------------------------------------
set "CMAKE_EXE="
set "CMAKE_MODE=exe"
where cmake >nul 2>nul
if not errorlevel 1 set "CMAKE_EXE=cmake"

if not defined CMAKE_EXE (
    for /f "delims=" %%i in ('where /r "%ProgramFiles%\Microsoft Visual Studio" cmake.exe 2^>nul') do (
        if not defined CMAKE_EXE set "CMAKE_EXE=%%i"
    )
)
if not defined CMAKE_EXE (
    if exist "%ProgramFiles%\CMake\bin\cmake.exe" set "CMAKE_EXE=%ProgramFiles%\CMake\bin\cmake.exe"
)
if not defined CMAKE_EXE (
    if exist "%LOCALAPPDATA%\Programs\CMake\bin\cmake.exe" set "CMAKE_EXE=%LOCALAPPDATA%\Programs\CMake\bin\cmake.exe"
)
if not defined CMAKE_EXE (
    if exist "%~dp0.tools\cmake\bin\cmake.exe" set "CMAKE_EXE=%~dp0.tools\cmake\bin\cmake.exe"
)
if not defined CMAKE_EXE (
    python -m cmake --version >nul 2>nul
    if not errorlevel 1 (
        set "CMAKE_MODE=python"
        set "CMAKE_EXE=python -m cmake"
    )
)
if not defined CMAKE_EXE (
    echo [ERROR] CMake was not found.
    echo         Install CMake 3.16+ ^(https://cmake.org/download/^) or run:
    echo             pip install cmake
    goto :fail
)

rem ------------------------------------------------------------
rem  Locate Python with matplotlib (needed for plots).
rem ------------------------------------------------------------
set "PYTHON_EXE="
where python >nul 2>nul
if not errorlevel 1 set "PYTHON_EXE=python"
if not defined PYTHON_EXE (
    where py >nul 2>nul
    if not errorlevel 1 set "PYTHON_EXE=py -3"
)
if not defined PYTHON_EXE (
    echo [ERROR] Python 3 was not found in PATH.
    echo         Install Python and matplotlib: pip install matplotlib
    goto :fail
)
%PYTHON_EXE% -c "import matplotlib" >nul 2>nul
if errorlevel 1 (
    echo [ERROR] Python module matplotlib is not available for "%PYTHON_EXE%".
    echo         Install it with: %PYTHON_EXE% -m pip install matplotlib
    goto :fail
)

rem ------------------------------------------------------------
rem  Locate Doxygen (PATH or common installation folders).
rem ------------------------------------------------------------
set "DOXYGEN_EXE="
for %%D in (
    "%LOCALAPPDATA%\Programs\doxygen\doxygen.exe"
    "%LOCALAPPDATA%\Programs\doxygen\bin\doxygen.exe"
    "C:\Program Files\doxygen\bin\doxygen.exe"
    "C:\Program Files\doxygen\doxygen.exe"
    "C:\Program Files (x86)\doxygen\bin\doxygen.exe"
    "%~dp0.tools\doxygen\doxygen.exe"
    "%~dp0.tools\doxygen\bin\doxygen.exe"
) do (
    if not defined DOXYGEN_EXE if exist "%%~D" set "DOXYGEN_EXE=%%~D"
)
if not defined DOXYGEN_EXE (
    where doxygen >nul 2>nul
    if not errorlevel 1 set "DOXYGEN_EXE=doxygen"
)
if not defined DOXYGEN_EXE (
    echo [ERROR] Doxygen was not found.
    echo         Install Doxygen ^(https://www.doxygen.nl/download.html^) or put
    echo         doxygen.exe into .tools\doxygen\.
    goto :fail
)

rem ------------------------------------------------------------
rem  Choose the generator: MinGW Makefiles or the default one.
rem ------------------------------------------------------------
set "GENERATOR_NAME="
where g++ >nul 2>nul
if not errorlevel 1 (
    where mingw32-make >nul 2>nul
    if not errorlevel 1 (
        set "GENERATOR_NAME=MinGW Makefiles"
        echo [INFO] Toolchain: MinGW g++ / mingw32-make.
    )
)
if not defined GENERATOR_NAME (
    echo [INFO] Toolchain: default CMake generator.
)

echo [INFO] CMake:   %CMAKE_EXE%
echo [INFO] Python:  %PYTHON_EXE%
echo [INFO] Doxygen: %DOXYGEN_EXE%
echo.

rem ============================================================
echo ============================================================
echo  [STEP 1/5] Configuring the project ^(CMake^)
echo ============================================================
if defined GENERATOR_NAME (
    call :cmake -S . -B "%BUILD_DIR%" -G "%GENERATOR_NAME%" -DCMAKE_BUILD_TYPE=%BUILD_TYPE%
) else (
    call :cmake -S . -B "%BUILD_DIR%" -DCMAKE_BUILD_TYPE=%BUILD_TYPE%
)
if errorlevel 1 (
    echo [ERROR] CMake configuration failed.
    goto :fail
)

echo.
echo ============================================================
echo  [STEP 2/5] Building the program and tests
echo ============================================================
call :cmake --build "%BUILD_DIR%" --config %BUILD_TYPE% --parallel
if errorlevel 1 (
    echo [ERROR] Build failed.
    goto :fail
)

echo.
echo ============================================================
echo  [STEP 3/5] Running Google Test suites
echo ============================================================
set "TEST_EXE=%BUILD_DIR%\bin\otis_lab3_ii02922_tests.exe"
if not exist "%TEST_EXE%" (
    echo [ERROR] Test executable was not found: %TEST_EXE%
    goto :fail
)
"%TEST_EXE%" --gtest_color=no > test_report.txt 2>&1
set "TEST_RESULT=!ERRORLEVEL!"
type test_report.txt
if not "!TEST_RESULT!"=="0" (
    echo [ERROR] Google Test failed with exit code !TEST_RESULT!.
    goto :fail
)
echo [INFO] All Google Test suites passed. Report: %CD%\test_report.txt

echo.
echo ============================================================
echo  [STEP 4/5] Demo simulation ^(--demo^) and plots ^(matplotlib^)
echo ============================================================
set "DEMO_EXE=%BUILD_DIR%\bin\otis_lab3_ii02922.exe"
if not exist "%DEMO_EXE%" (
    echo [ERROR] Program executable was not found: %DEMO_EXE%
    goto :fail
)
"%DEMO_EXE%" --demo > demo_output.txt 2>&1
set "DEMO_RESULT=!ERRORLEVEL!"
type demo_output.txt
if not "!DEMO_RESULT!"=="0" (
    echo [ERROR] Demo simulation failed with exit code !DEMO_RESULT!.
    goto :fail
)
%PYTHON_EXE% plot.py
if errorlevel 1 (
    echo [ERROR] Plot generation failed.
    goto :fail
)
echo [INFO] CSV tables: %CD%\results
echo [INFO] Plots:       %CD%\doc\img

echo.
echo ============================================================
echo  [STEP 5/5] Generating Doxygen documentation
echo ============================================================
"%DOXYGEN_EXE%" Doxyfile > doxygen.log 2>&1
set "DOXY_RESULT=!ERRORLEVEL!"
if exist doxygen.log type doxygen.log
if not "!DOXY_RESULT!"=="0" (
    echo [ERROR] Doxygen failed with exit code !DOXY_RESULT!.
    goto :fail
)
if not exist "doc\html\index.html" (
    echo [ERROR] Doxygen output was not found: doc\html\index.html
    goto :fail
)
rem .nojekyll lets GitHub Pages serve Doxygen files starting with '_'.
if not exist "doc\html\.nojekyll" type nul > "doc\html\.nojekyll"
echo [INFO] Doxygen HTML: %CD%\doc\html\index.html

echo.
echo ============================================================
echo  RESULT: BUILD, TESTS, PLOTS AND DOCS COMPLETED SUCCESSFULLY
echo ============================================================
echo  Tests report : %CD%\test_report.txt
echo  Demo output  : %CD%\demo_output.txt
echo  CSV results  : %CD%\results
echo  Plots        : %CD%\doc\img
echo  Doxygen docs : %CD%\doc\html\index.html
echo ============================================================

if "%OPEN_DOCS%"=="1" (
    echo.
    echo [INFO] Opening Doxygen documentation in the browser...
    start "" "%CD%\doc\html\index.html"
)
if "%PAUSE_AT_END%"=="1" pause
exit /b 0

:fail
echo.
echo ============================================================
echo  BUILD OR TEST PIPELINE FAILED. See the log above.
echo ============================================================
if "%PAUSE_AT_END%"=="1" pause
exit /b 1

rem ------------------------------------------------------------
rem  Unified CMake launcher: cmake.exe or "python -m cmake".
rem ------------------------------------------------------------
:cmake
if /i "%CMAKE_MODE%"=="python" (
    python -m cmake %*
    exit /b !ERRORLEVEL!
)
"%CMAKE_EXE%" %*
exit /b %ERRORLEVEL%
