@echo off
echo ===========================
echo [STEP 1/3] Compiling project...
echo ===========================
cd /d "%~dp0"
if not exist build mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64 "-DCMAKE_POLICY_VERSION_MINIMUM=3.10"
cmake --build . --config Debug
if %ERRORLEVEL% NEQ 0 ( pause & exit /b )

echo ===========================
echo [STEP 2/3] Running tests...
echo ===========================
.\Debug\pid_tests.exe
if %ERRORLEVEL% NEQ 0 ( pause & exit /b )

echo ===========================
echo [STEP 3/3] Generating Doxygen...
echo ===========================
cd ..\doc
doxygen Doxyfile
start "" "D:\OTIS\OTIS-2026\trunk\ii02906\task_03\doc\html\index.html"
cd ..\src
pause