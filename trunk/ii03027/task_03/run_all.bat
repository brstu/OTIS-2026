@echo off
chcp 65001 >nul
echo ===================================================
echo [STEP 1/4] Compiling and Testing...
echo ===================================================
if not exist build mkdir build
cd build
cmake .. -G "MinGW Makefiles"
cmake --build .
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    pause
    exit /b %ERRORLEVEL%
)
ctest --output-on-failure
cd ..

echo.
echo ===================================================
echo [STEP 2/4] Running Simulation (Manual Input)...
echo ===================================================
echo Пожалуйста, введите параметры для симуляции в консоли ниже.
echo.
cd build
pid_app.exe
cd ..

echo.
echo ===================================================
echo [STEP 3/4] Generating Plot and Doxygen Docs...
echo ===================================================
:: Построение графика
python plot.py
if %ERRORLEVEL% NEQ 0 (
    echo [WARNING] Python plot failed! Check if python and matplotlib are installed.
)

:: Генерация документации
doxygen Doxyfile
if %ERRORLEVEL% NEQ 0 (
    echo [WARNING] Doxygen generation failed or not installed!
)

echo.
echo ===================================================
echo [STEP 4/4] Execution Finished Successfully!
echo ===================================================
:: Открываем документацию в браузере
echo Открываем документацию в браузере...
start "" "doc\html\index.html"

pause