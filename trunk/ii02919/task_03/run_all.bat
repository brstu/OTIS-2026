@echo off
echo =======================================
echo  [STEP 1/3] Compiling and Testing...
echo =======================================
if not exist build mkdir build
cd build
cmake .. -G "MinGW Makefiles"
cmake --build .
if %ERRORLEVEL% NEQ 0 exit /b %ERRORLEVEL%
ctest --output-on-failure
cd ..

echo =======================================
echo  [STEP 2/3] Generating Doxygen Docs...
echo =======================================
doxygen Doxyfile
if %ERRORLEVEL% NEQ 0 exit /b %ERRORLEVEL%

echo =======================================
echo  [STEP 3/3] Execution Finished Successfully!
echo =======================================
pause
