@echo off
chcp 65001 > nul
setlocal

rem Проверка наличия CMake в системе
where cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo  *** CMake не найден в PATH ***
    echo  Установите CMake: winget install -e --id Kitware.CMake
    goto error
)

rem Автоопределение тулчейна: MinGW (при наличии g++ и make) или генератор по умолчанию
set "GENERATOR="
where g++ >nul 2>nul
if %errorlevel% neq 0 goto use_default_gen
where mingw32-make >nul 2>nul
if %errorlevel% neq 0 goto use_default_gen
set GENERATOR=-G "MinGW Makefiles"
goto build

:use_default_gen
echo Toolchain: генератор по умолчанию.

:build
echo Конфигурация и сборка проекта...
cmake -S . -B build %GENERATOR%
if errorlevel 1 goto error
cmake --build build --config Release
if errorlevel 1 goto error

rem Поиск и запуск исполняемого файла тестов
set "TEST_EXE=build\Release\unit_tests.exe"
if not exist "%TEST_EXE%" set "TEST_EXE=build\unit_tests.exe"
if exist "%TEST_EXE%" (
    echo.
    echo Запуск модульных тестов Google Test...
    "%TEST_EXE%"
    if errorlevel 1 goto error
)

rem Генерация документации Doxygen при наличии утилиты
where doxygen >nul 2>nul
if %errorlevel% equ 0 (
    echo.
    echo Генерация документации Doxygen...
    doxygen Doxyfile
)

rem Поиск исполняемого файла симуляции
set "EXE=build\Release\pid_app.exe"
if not exist "%EXE%" set "EXE=build\pid_app.exe"
if not exist "%EXE%" (
    echo  *** pid_app.exe не найден после сборки! ***
    goto error
)

:run_program
echo.
echo Запуск симуляции САУ...
echo Ответьте на вопросы: объект управления, параметры ПИД, уставка w, режим A/B.
echo.
"%EXE%"
if errorlevel 1 goto end

rem Построение графика при наличии сформированного CSV
if exist pid_result.csv (
    echo.
    echo Построение графиков...
    where python >nul 2>nul
    if %errorlevel% equ 0 (
        python plot.py
    ) else (
        where py >nul 2>nul
        if %errorlevel% equ 0 py plot.py
    )
)

:end
echo.
pause
exit /b 0

:error
echo.
echo *** ОШИБКА! Смотрите вывод выше. ***
pause
exit /b 1