@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "rc=1"
echo [1/5] Configuring CMake...
where cmake >nul 2>&1
if errorlevel 1 goto nocmake
if defined CMAKE_GENERATOR goto normal
if exist "build\CMakeCache.txt" goto normal
where g++ >nul 2>&1
if errorlevel 1 goto normal
where mingw32-make >nul 2>&1
if errorlevel 1 goto normal
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
if errorlevel 1 goto fail
goto compile
:normal
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
if errorlevel 1 goto fail
:compile
echo [2/5] Building application and tests...
cmake --build build --config Release --parallel 4
if errorlevel 1 goto fail
echo [3/5] Running Google Test...
ctest --test-dir build -C Release --no-tests=error --output-on-failure --output-junit test_report.xml -O "%CD%\test_report.txt"
if errorlevel 1 goto fail
echo [4/5] Generating Doxygen HTML...
set "doxy=doxygen"
if exist "%ProgramFiles%\doxygen\bin\doxygen.exe" set "doxy=%ProgramFiles%\doxygen\bin\doxygen.exe"
"%doxy%" Doxyfile
if errorlevel 1 goto nodoxy
if not exist "doc\html\index.html" goto nodoxy
echo [5/5] Running example: model 1.3, target 20, 30 steps...
"build\bin\task_03_ii02914.exe" --demo
if errorlevel 1 goto fail
echo OK: test_report.txt, build\test_report.xml, doc\html\index.html, result.csv, plot.svg
echo Use run.bat for interactive input.
if /i not "%~1"=="--no-pause" start "" "%CD%\plot.svg"
set "rc=0"
goto end
:nocmake
echo Install CMake 3.21 or later and add it to PATH.
goto fail
:nodoxy
echo Install Doxygen and check PATH or see the messages above. The built program can run via run.bat.
:fail
echo The full workflow did not complete.
:end
popd
if /i not "%~1"=="--no-pause" pause
exit /b %rc%
