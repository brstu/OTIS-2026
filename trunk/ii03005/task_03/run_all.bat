@echo off
setlocal EnableExtensions
cd /d "%~dp0"
chcp 65001 >nul
set "tests=ON"
set "dir=build"
if /i "%~1"=="quick" (
    set "tests=OFF"
    set "dir=build-quick"
)

echo [1/5] CMake configuration
set "generator=MinGW Makefiles"
where ninja >nul 2>&1 && set "generator=Ninja"
if exist "%dir%\CMakeCache.txt" (
    cmake -S . -B "%dir%" -DBUILD_TESTING=%tests%
) else (
    cmake -S . -B "%dir%" -G "%generator%" -DCMAKE_CXX_COMPILER=g++ -DBUILD_TESTING=%tests%
)
if errorlevel 1 goto failed
echo [2/5] Building task_03
cmake --build "%dir%" --parallel 3
if errorlevel 1 goto failed
if "%tests%"=="OFF" goto simulate

echo [3/5] Running Google Test
ctest --test-dir "%dir%" --output-on-failure
if errorlevel 1 goto failed
echo [4/5] Generating Doxygen documentation
doxygen Doxyfile
if errorlevel 1 goto failed

:simulate
echo [5/5] Temperature control
pushd "%dir%"
"src\ii03005_task_03.exe" %2
set "status=%errorlevel%"
popd
if not "%status%"=="0" goto failed
if /i not "%~2"=="--no-open" pause
exit /b 0

:failed
echo [ERROR] Check the messages above.
if /i not "%~2"=="--no-open" pause
exit /b 1
