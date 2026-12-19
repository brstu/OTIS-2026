@echo off
setlocal
pushd "%~dp0" || exit /b 1
where cmake >nul 2>&1
if errorlevel 1 goto missing
set "generator="
if defined CMAKE_GENERATOR goto configure
if exist build\CMakeCache.txt goto configure
where g++ >nul 2>&1
if errorlevel 1 goto configure
where mingw32-make >nul 2>&1
if not errorlevel 1 set "generator=MinGW"
:configure
echo [1/3] Configuring project...
if defined generator (
    cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
) else (
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
)
if errorlevel 1 goto failed
echo [2/3] Building project...
cmake --build build --config Release --parallel 4
if errorlevel 1 goto failed
if /i "%~1"=="tests" goto success
echo [3/3] Starting simulation...
"build\bin\task_02_ii02914.exe"
if errorlevel 1 goto failed
start "" "%CD%\plot.svg"
:success
set "rc=0"
goto end
:missing
echo Install CMake 3.21 or later and add it to PATH.
:failed
set "rc=1"
:end
popd
if /i not "%~1"=="tests" pause
exit /b %rc%
