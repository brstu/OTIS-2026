@echo off
chcp 65001 >nul
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"
title OTIS lab 2 - build and tests (ii02922)

set "BUILD_DIR=build_tests"
set "BUILD_TYPE=Debug"
set "COVERAGE=0"

echo ============================================================
echo  Laboratory work No.2, variant 11
echo  Savko Nikita, group II-29 (ii02922)
echo  Building the project and running Google Test suites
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
rem  Locate CMake: PATH -> Visual Studio -> .tools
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
    echo         A portable copy can also be put into .tools\cmake\bin\.
    goto :fail
)

rem ------------------------------------------------------------
rem  Choose the generator: MinGW (gcov coverage) or MSVC.
rem ------------------------------------------------------------
set "GENERATOR_NAME="
set "GENERATOR_ARGS="
where g++ >nul 2>nul
if not errorlevel 1 (
    set "GENERATOR_NAME=MinGW Makefiles"
    set "GENERATOR_ARGS=-DCMAKE_BUILD_TYPE=%BUILD_TYPE% -DOTIS_ENABLE_COVERAGE=ON"
    set "COVERAGE=1"
    echo [INFO] MinGW g++ found - generator: MinGW Makefiles, coverage: ON.
) else (
    echo [INFO] MinGW not found - using the default MSVC generator.
    echo        Coverage requires GCC/gcov and will be skipped.
)

echo.
echo [1/4] Configuring the project...
if defined GENERATOR_NAME (
    call :cmake -S . -B "%BUILD_DIR%" -G "%GENERATOR_NAME%" %GENERATOR_ARGS%
) else (
    call :cmake -S . -B "%BUILD_DIR%" %GENERATOR_ARGS%
)
if errorlevel 1 goto :fail

echo.
echo [2/4] Building the program and the tests...
call :cmake --build "%BUILD_DIR%" --config %BUILD_TYPE% --parallel
if errorlevel 1 goto :fail

echo.
echo [3/4] Running Google Test...
set "TEST_RESULT=1"
where ctest >nul 2>nul
if not errorlevel 1 (
    ctest --test-dir "%BUILD_DIR%" -C %BUILD_TYPE% --output-on-failure
    set "TEST_RESULT=!ERRORLEVEL!"
) else (
    echo [INFO] ctest not found - starting the test executable directly.
    if exist "%BUILD_DIR%\bin\otis_tests.exe" (
        "%BUILD_DIR%\bin\otis_tests.exe" --gtest_brief=1
        set "TEST_RESULT=!ERRORLEVEL!"
    ) else (
        echo [ERROR] Test executable was not found.
    )
)

rem ------------------------------------------------------------
rem  Code coverage (gcovr) is available for GCC builds only.
rem ------------------------------------------------------------
set "GCOVR="
if "%COVERAGE%"=="1" (
    where gcovr >nul 2>nul
    if not errorlevel 1 set "GCOVR=gcovr"
    if not defined GCOVR (
        python -m gcovr --version >nul 2>nul
        if not errorlevel 1 set "GCOVR=python -m gcovr"
    )
)

echo.
echo [4/4] Code coverage...
set "HTML_REPORT="
if not "%COVERAGE%"=="1" (
    echo [INFO] Coverage skipped: enabled only for GCC/gcov builds.
    echo        HTML report is not created without GCC/gcov.
) else if not defined GCOVR (
    echo [INFO] gcovr not found. Install it with: pip install gcovr
    echo        The tests are already built and executed successfully.
) else (
    %GCOVR% --root . --filter "src/.*" --exclude ".*main\.cpp" ^
        --txt --output coverage.txt
    if errorlevel 1 (
        echo [WARNING] Failed to build the text coverage report.
    ) else (
        type coverage.txt
    )
    %GCOVR% --root . --filter "src/.*" --exclude ".*main\.cpp" ^
        --html-details --output coverage.html
    if exist "coverage.html" (
        set "HTML_REPORT=%CD%\coverage.html"
        echo [INFO] HTML report: %CD%\coverage.html
    ) else (
        echo [WARNING] HTML coverage report was not created.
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
if defined HTML_REPORT (
    echo.
    echo [INFO] Opening the coverage report in the browser...
    start "" "%HTML_REPORT%"
)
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
