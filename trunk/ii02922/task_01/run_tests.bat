@echo off
chcp 65001 >nul
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"
title OTIS lab 1 - build and tests (ii02922)

set "BUILD_DIR=build_tests"
set "BUILD_TYPE=Debug"

echo ============================================================
echo  Laboratory work No.1, variant 11
echo  Savko Nikita, group II-29 (ii02922)
echo  Building the project and running Google Test suites
echo ============================================================
echo.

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
    echo         Install CMake 3.16+ ^(https://cmake.org/download/^) and add
    echo         it to PATH, or just run: pip install cmake
    goto :fail
)

rem ------------------------------------------------------------
rem  Choose the generator.
rem ------------------------------------------------------------
set "GENERATOR_NAME="
where g++ >nul 2>nul
if not errorlevel 1 (
    set "GENERATOR_NAME=MinGW Makefiles"
    echo [INFO] MinGW g++ found - generator: MinGW Makefiles.
) else (
    echo [INFO] MinGW not found - using the default CMake generator.
)

echo.
echo [1/3] Configuring the project...
if defined GENERATOR_NAME (
    call :cmake -S . -B "%BUILD_DIR%" -G "%GENERATOR_NAME%" -DCMAKE_BUILD_TYPE=%BUILD_TYPE%
) else (
    call :cmake -S . -B "%BUILD_DIR%"
)
if errorlevel 1 goto :fail

echo.
echo [2/3] Building the program and the tests...
call :cmake --build "%BUILD_DIR%" --config %BUILD_TYPE% --parallel
if errorlevel 1 goto :fail

echo.
echo [3/3] Running Google Test...
set "TEST_RESULT=1"
where ctest >nul 2>nul
if not errorlevel 1 (
    ctest --test-dir "%BUILD_DIR%" -C %BUILD_TYPE% --output-on-failure
    set "TEST_RESULT=!ERRORLEVEL!"
) else (
    if exist "%BUILD_DIR%\bin\otis_lab1_ii02922_tests.exe" (
        "%BUILD_DIR%\bin\otis_lab1_ii02922_tests.exe" --gtest_brief=1
        set "TEST_RESULT=!ERRORLEVEL!"
    ) else (
        echo [ERROR] Test executable was not found.
    )
)

echo.
echo ============================================================
if "%TEST_RESULT%"=="0" (
    echo  RESULT: ALL TESTS PASSED
) else (
    echo  RESULT: TESTS FAILED ^(exit code %TEST_RESULT%^)
)
echo  Build directory: %BUILD_DIR%
echo ============================================================
if not "%TEST_RESULT%"=="0" goto :fail

pause
exit /b 0

:fail
echo.
echo ============================================================
echo  BUILD OR TESTS FAILED. Copy the log above and send it to the
echo  teacher.
echo ============================================================
pause
exit /b 1

:cmake
if /i "%CMAKE_MODE%"=="python" (
    python -m cmake %*
    exit /b !ERRORLEVEL!
)
"%CMAKE_EXE%" %*
exit /b %ERRORLEVEL%
