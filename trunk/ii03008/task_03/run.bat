@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"

where cmake >nul 2>nul
if errorlevel 1 (
    echo Ошибка: CMake не найден в PATH.
    exit /b 1
)

set "GEN="
where g++ >nul 2>nul
if errorlevel 1 goto generator_ready
where mingw32-make >nul 2>nul
if errorlevel 1 goto generator_ready
set GEN=-G "MinGW Makefiles"
:generator_ready

cmake -S . -B build %GEN%
if errorlevel 1 exit /b 1

cmake --build build --config Release
if errorlevel 1 exit /b 1

ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 exit /b 1

pushd build
if exist "Release\task_03_ii03008.exe" (
    "Release\task_03_ii03008.exe"
) else (
    task_03_ii03008.exe
)
set APP_RESULT=%errorlevel%
if not "%APP_RESULT%"=="0" (
    popd
    exit /b %APP_RESULT%
)

set "PYTHON=py"
where py >nul 2>nul
if errorlevel 1 (
    set "PYTHON=python"
    where python >nul 2>nul
    if errorlevel 1 (
        echo Ошибка: установите Python, чтобы построить график.
        popd
        exit /b 1
    )
)
%PYTHON% plot.py pid_result.csv pid_result.png
set PLOT_RESULT=%errorlevel%
popd

if not "%PLOT_RESULT%"=="0" (
    echo Ошибка построения графика. Проверьте установку matplotlib.
    exit /b %PLOT_RESULT%
)

echo График сохранен: build\pid_result.png
endlocal
