@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0" || exit /b 1
set "PYTHONIOENCODING=utf-8"
set "PATH=%USERPROFILE%\gcc\bin;%ProgramFiles%\doxygen\bin;%PATH%"
echo [1/5] Checking tools and dependencies...
for %%T in (cmake ctest doxygen g++) do (
    where %%T >nul 2>&1 || (
        echo Missing tool: %%T
        goto fail
    )
)
set "PY="
for /f "delims=" %%P in ('py -3 -c "import sys; print(sys.executable)" 2^>nul') do set "PY=%%P"
if not defined PY if exist "%USERPROFILE%\AppData\Local\Programs\Python\Python313\python.exe" set "PY=%USERPROFILE%\AppData\Local\Programs\Python\Python313\python.exe"
if not defined PY for %%P in (python.exe) do set "PY=%%~$PATH:P"
"%PY%" -c "import matplotlib" || (
    echo Install matplotlib: "%PY%" -m pip install matplotlib
    goto fail
)
set "GEN=MinGW Makefiles"
set "MAKE="
where ninja >nul 2>&1
if not errorlevel 1 (
    set "GEN=Ninja"
) else (
    for %%M in (make.exe mingw32-make.exe) do if not "%%~$PATH:M"=="" set "MAKE=%%~$PATH:M"
)
set "GTEST="
if exist "..\task_02\build\_deps\googletest-src\CMakeLists.txt" set "GTEST=%CD%\..\task_02\build\_deps\googletest-src"
if exist "..\task_02\third_party\googletest\CMakeLists.txt" set "GTEST=%CD%\..\task_02\third_party\googletest"
if defined GTEST set GTEST=-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST="%GTEST%"
if defined MAKE set MAKE=-DCMAKE_MAKE_PROGRAM="%MAKE%"

echo [2/5] Building with CMake...
cmake -S . -B build -G "%GEN%" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++ -DCMAKE_C_COMPILER=gcc "-DPython3_EXECUTABLE=%PY%" -DBUILD_TESTING=ON %MAKE% %GTEST% || goto fail
cmake --build build --parallel 4 || goto fail
echo [3/5] Running Google Test...
ctest --test-dir build --output-on-failure --no-tests=error || goto fail
echo [4/5] Generating doc\html\index.html...
doxygen Doxyfile || goto fail
echo [5/5] Running simulation...
set "PID_BATCH=1"
build\src\ii03002_task_03.exe %* || goto fail
if /i not "%~1"=="--csv-only" pause
exit /b 0

:fail
echo Task 03 failed. See the message above.
pause
exit /b 1
