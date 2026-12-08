
@echo off
chcp 65001 > nul
setlocal

cd /d "%~dp0"

echo ==========================================
echo       OTIS - TASK 03 - VARIANT 5
echo ==========================================
echo.

echo [1/6] Настройка проекта...
cmake -S . -B build
if errorlevel 1 goto error

echo.
echo [2/6] Компиляция проекта...
cmake --build build --config Debug
if errorlevel 1 goto error

echo.
echo [3/6] Запуск тестов Google Test...
ctest --test-dir build -C Debug --output-on-failure
if errorlevel 1 goto error

echo.
echo [4/6] Генерация документации Doxygen...

where doxygen >nul 2>nul
if errorlevel 1 (
    echo Ошибка: Doxygen не найден в PATH!
    goto error
)

if not exist "Doxyfile" (
    echo Ошибка: файл Doxyfile не найден!
    goto error
)

doxygen Doxyfile
if errorlevel 1 goto error

if not exist "doc\html\index.html" (
    echo Ошибка: документация не создана!
    goto error
)

echo Документация успешно создана: doc\html\index.html

echo.
echo [5/6] Запуск моделирования...
echo.
echo Введите параметры модели в открывшейся программе.
echo.

if not exist "build\Debug\task_03.exe" goto error

build\Debug\task_03.exe
if errorlevel 1 goto error

echo.
echo CSV-файл сохранен.
echo.

echo [6/6] Построение графиков...

if not exist "results.csv" (
    echo Ошибка: results.csv не найден!
    goto error
)

python -c "import matplotlib" >nul 2>nul

if errorlevel 1 (
    echo Установка Matplotlib...
    python -m pip install matplotlib
    if errorlevel 1 goto error
)

python plot_results.py
if errorlevel 1 goto error

echo.
echo ==========================================
echo          ВСЕ ЭТАПЫ ВЫПОЛНЕНЫ!
echo ==========================================
echo.
echo Результаты:
echo results.csv
echo transition_process.png
echo error_graph.png
echo doc\html\index.html
echo.

pause
exit /b 0

:error
echo.
echo ==========================================
echo             ОШИБКА!
echo ==========================================
echo Проверьте сообщение выше.
pause
exit /b 1
