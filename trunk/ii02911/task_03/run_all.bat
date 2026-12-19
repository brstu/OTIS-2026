@echo off
chcp 65001 >nul
cd /d "%~dp0"

cmake -S . -B build -DBUILD_TESTING=OFF
if errorlevel 1 goto error

cmake --build build --config Release
if errorlevel 1 goto error

echo.
echo Build completed.
echo Run build\Release\task03_app.exe or build\task03_app.exe
pause
exit /b 0

:error
echo.
echo Build failed. Read the error messages above.
pause
exit /b 1
