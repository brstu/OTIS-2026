@echo off
setlocal

echo =======================================
echo  [STEP 1/3] Compiling and Testing...
echo =======================================

if not exist build mkdir build
cd build

where mingw32-make >nul 2>&1
if %ERRORLEVEL% equ 0 goto :use_mingw
goto :use_msvc

:use_mingw
echo [INFO] MinGW detected. Configuring with MinGW Makefiles...
cmake ../src -G "MinGW Makefiles"
if %ERRORLEVEL% neq 0 goto :build_fail

cmake --build .
if %ERRORLEVEL% neq 0 goto :build_fail

ctest -V --output-on-failure
if %ERRORLEVEL% neq 0 goto :test_fail
goto :step_doxygen

:use_msvc
echo [INFO] Configuring with default CMake generator - MSVC...
cmake ../src
if %ERRORLEVEL% neq 0 goto :build_fail

cmake --build . --config Debug
if %ERRORLEVEL% neq 0 goto :build_fail

ctest -C Debug -V --output-on-failure
if %ERRORLEVEL% neq 0 goto :test_fail
goto :step_doxygen

:step_doxygen
cd ..

echo =======================================
echo  [STEP 2/3] Generating Doxygen Docs...
echo =======================================

doxygen Doxyfile
if %ERRORLEVEL% neq 0 goto :doxygen_fail

if not exist doc\html\index.html goto :doxygen_missing

echo =======================================
echo  [STEP 3/3] Execution Finished Successfully!
echo =======================================
pause
exit /b 0

:build_fail
echo [ERROR] Build failed!
cd ..
pause
exit /b 1

:test_fail
echo [ERROR] Unit tests failed!
cd ..
pause
exit /b 1

:doxygen_fail
echo [ERROR] Doxygen generation failed!
pause
exit /b 1

:doxygen_missing
echo [ERROR] doc\html\index.html was not generated!
pause
exit /b 1