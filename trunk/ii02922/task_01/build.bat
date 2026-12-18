@echo off
chcp 65001 >nul
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"
title OTIS lab 1 - variant 11 (ii02922)

set "EXE=build\bin\otis_lab1_ii02922.exe"
set "VCVARS="
set "VSINSTALL="

echo ============================================================
echo  Laboratory work No.1, variant 11
echo  Savko Nikita, group II-29 (ii02922)
echo ============================================================
echo.

rem  Fast path: "build.bat --run" starts the already built program
rem  without recompiling (useful when the project is already built).
if /i "%~1"=="--run" (
    if exist "%EXE%" goto :run_program
    echo [INFO] Executable not found - the project will be built first.
)

rem  Skip recompiling when the executable is newer than all sources:
rem  repeated launches then open the interactive mode immediately.
if not exist "%EXE%" goto :build_needed
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command "$e = Get-Item -LiteralPath '%EXE%'; $newer = Get-ChildItem -LiteralPath 'src' -Recurse -File -Include *.cpp,*.h | Where-Object { $_.LastWriteTime -gt $e.LastWriteTime }; if ($newer) { exit 1 } else { exit 0 }"
if errorlevel 1 goto :build_needed
echo [INFO] Executable is up to date - skipping the build.
goto :run_program

:build_needed

rem ------------------------------------------------------------
rem  Choose a build method: CMake -> MSVC -> MinGW g++
rem ------------------------------------------------------------
where cmake >nul 2>nul
if not errorlevel 1 goto :build_cmake

where cl >nul 2>nul
if not errorlevel 1 goto :build_cl

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSINSTALL=%%i"
)
if defined VSINSTALL (
    set "VCVARS=!VSINSTALL!\VC\Auxiliary\Build\vcvars64.bat"
    if exist "!VCVARS!" goto :build_cl
)

where g++ >nul 2>nul
if not errorlevel 1 goto :build_gpp

echo [ERROR] Neither CMake nor a C++ compiler was found.
echo.
echo Install one of the following:
echo   1) CMake: https://cmake.org/download/
echo      (enable "Add CMake to the system PATH" during installation);
echo   2) Visual Studio 2022/2026 with the workload
echo      "Desktop development with C++";
echo   3) MinGW-w64 (g++) and add its bin folder to PATH.
goto :fail

rem ------------------------------------------------------------
rem  Build through CMake (the way required by the assignment)
rem ------------------------------------------------------------
:build_cmake
echo [1/3] Configuring the project with CMake...
set "GENERATOR="
set "BUILD_TYPE="
where g++ >nul 2>nul
if not errorlevel 1 (
    set "GENERATOR=-G MinGW Makefiles"
    set "BUILD_TYPE=-DCMAKE_BUILD_TYPE=Release"
    echo [INFO] MinGW g++ found - using the "MinGW Makefiles" generator.
) else (
    echo [INFO] MinGW not found - using the default CMake generator.
)
cmake -S . -B build %GENERATOR% %BUILD_TYPE%
if errorlevel 1 goto :fail

echo [2/3] Building...
cmake --build build --config Release
if errorlevel 1 goto :fail
goto :check_exe

rem ------------------------------------------------------------
rem  Fallback: compile directly with MSVC (CMake is not required)
rem ------------------------------------------------------------
:build_cl
if not "!VCVARS!"=="" (
    echo [1/3] Visual Studio found - preparing the MSVC environment...
    call "!VCVARS!" >nul
    if errorlevel 1 goto :fail
) else (
    echo [1/3] cl.exe found in PATH.
)
if not exist "build\bin" mkdir "build\bin"
if not exist "build\obj" mkdir "build\obj"
echo [2/3] Compiling with MSVC (CMake is not required)...
cl /nologo /std:c++17 /EHsc /O2 /W4 /utf-8 /MP /Fo:"build\obj\\" /Fe:"%EXE%" src\main.cpp src\InputSignal.cpp src\Model1_1.cpp src\Model2_5.cpp src\Model3_9.cpp src\Simulator.cpp src\StabilityAnalyzer.cpp
if errorlevel 1 goto :fail
goto :check_exe

rem ------------------------------------------------------------
rem  Fallback: compile directly with MinGW g++
rem ------------------------------------------------------------
:build_gpp
echo [1/3] MinGW g++ found - building without CMake...
if not exist "build\bin" mkdir "build\bin"
echo [2/3] Compiling with g++...
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -o "%EXE%" src\main.cpp src\InputSignal.cpp src\Model1_1.cpp src\Model2_5.cpp src\Model3_9.cpp src\Simulator.cpp src\StabilityAnalyzer.cpp
if errorlevel 1 goto :fail
goto :check_exe

rem ------------------------------------------------------------
rem  Check the executable and run the program interactively
rem ------------------------------------------------------------
:check_exe
if not exist "%EXE%" (
    echo [ERROR] Executable not found: %EXE%
    goto :fail
)

echo.
echo [3/3] Build finished: %EXE%
goto :run_program

rem ------------------------------------------------------------
rem  Run the program interactively
rem ------------------------------------------------------------
:run_program
echo.
echo ============================================================
echo  RUNNING THE PROGRAM
echo  Enter your own model, signal and coefficients below.
echo  (Press Enter to keep the default value, q to quit.)
echo ============================================================
echo.
"%EXE%"
if errorlevel 1 (
    echo.
    echo [WARNING] The program exited with a non-zero code.
)

echo.
where python >nul 2>nul
if errorlevel 1 (
    echo [INFO] Python not found - report plots were not rebuilt.
    echo        Ready-made plots are in doc\screenshots.
) else (
    set "PLOTS="
    set /p "PLOTS=Rebuild the report plots (plot_results.py)? [y/N]: "
    if /i "!PLOTS!"=="y" (
        python plot_results.py
        if errorlevel 1 echo [WARNING] Failed to build plots - check that matplotlib is installed.
    )
)

echo.
echo ============================================================
echo  DONE. The table is printed above.
echo  Run again without rebuilding: build.bat --run
echo  Plots: doc\screenshots
echo ============================================================
pause
exit /b 0

:fail
echo.
echo ============================================================
echo  BUILD FAILED. Copy the log above and send it to the teacher.
echo ============================================================
pause
exit /b 1
