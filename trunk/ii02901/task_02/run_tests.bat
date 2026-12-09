@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion

echo [1/6] Создание директории сборки...
if not exist build mkdir build
if %ERRORLEVEL% neq 0 (
    echo [ОШИБКА] Не удалось создать директорию build
    pause
    exit /b 1
)
cd build
echo OK
echo.

echo [2/6] Конфигурация проекта CMake (с --coverage)...
cmake ../src -G "MinGW Makefiles" -DCMAKE_CXX_FLAGS=--coverage > cmake_config.log 2>&1
if %ERRORLEVEL% neq 0 (
    echo [ОШИБКА] Ошибка конфигурации CMake!
    echo Подробности в файле: build\cmake_config.log
    echo.
    type cmake_config.log
    cd ..
    pause
    exit /b 1
)
echo OK
echo.

echo [3/6] Компиляция проекта...
cmake --build . > build.log 2>&1
if %ERRORLEVEL% neq 0 (
    echo [ОШИБКА] Ошибка компиляции!
    echo Подробности в файле: build\build.log
    echo.
    type build.log
    cd ..
    pause
    exit /b 1
)
echo OK
echo.

echo [4/6] Запуск модульных тестов...
echo ========================================
rem Сбрасываем старые счётчики gcov, чтобы данные не накапливались между запусками
del /s /q *.gcda >nul 2>&1

for /f "tokens=2 delims==" %%a in ('wmic OS Get localdatetime /value') do set "dt=%%a"
set "YEAR=%dt:~0,4%"
set "MONTH=%dt:~4,2%"
set "DAY=%dt:~6,2%"
set "HOUR=%dt:~8,2%"
set "MINUTE=%dt:~10,2%"
set "SECOND=%dt:~12,2%"
set "REPORT_NAME=test_report_%YEAR%-%MONTH%-%DAY%_%HOUR%-%MINUTE%-%SECOND%.txt"

if exist run_tests.exe (
    run_tests.exe > "%REPORT_NAME%" 2>&1
    set TEST_EXIT_CODE=%ERRORLEVEL%
    set "TEST_PATH=%REPORT_NAME%"
) else if exist Debug\run_tests.exe (
    Debug\run_tests.exe > "%REPORT_NAME%" 2>&1
    set TEST_EXIT_CODE=%ERRORLEVEL%
    set "TEST_PATH=%REPORT_NAME%"
) else if exist Release\run_tests.exe (
    Release\run_tests.exe > "%REPORT_NAME%" 2>&1
    set TEST_EXIT_CODE=%ERRORLEVEL%
    set "TEST_PATH=%REPORT_NAME%"
) else (
    echo [ОШИБКА] Исполняемый файл тестов не найден!
    cd ..
    pause
    exit /b 1
)
echo ========================================
echo.

echo [5/6] Покрытие кода тестами (gcov)...
echo ========================================
set "COV_FILE=coverage.txt"
(
    echo Покрытие кода тестами ^(gcov, строки^):
    echo ----------------------------------------
) > "%COV_FILE%"

set "TOTAL_LINES=0"
set "COVERED_LINES=0"
set "COV_DIR="
for /f "delims=" %%G in ('dir /b /s model.cpp.gcno 2^>nul') do if not defined COV_DIR set "COV_DIR=%%~dpG"

where gcov >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo [ВНИМАНИЕ] gcov не найден на PATH ^(должен входить в MinGW GCC^).
    >>"%COV_FILE%" echo [ВНИМАНИЕ] gcov не найден
) else if not defined COV_DIR (
    echo [ВНИМАНИЕ] Файлы .gcno не найдены ^(нет сборки с --coverage?^).
    >>"%COV_FILE%" echo [ВНИМАНИЕ] Файлы .gcno не найдены
) else (
    for %%F in (model input) do (
        for /f "tokens=2 delims=:" %%L in ('gcov -n "%COV_DIR%%%F.cpp.gcno" 2^>nul ^| findstr /c:"Lines executed"') do (
            for /f "tokens=1,3" %%a in ("%%L") do (
                set "PCT=%%a"
                set "CNT=%%b"
            )
            set "PCT=!PCT:~0,-1!"
            for /f "tokens=1 delims=." %%p in ("!PCT!") do set "PCT_INT=%%p"
            set /a COVERED_LINES += PCT_INT*CNT/100
            set /a TOTAL_LINES += CNT
            echo   %%F.cpp: %%L
            >>"%COV_FILE%" echo   %%F.cpp: %%L
        )
    )
    echo ----------------------------------------
    if !TOTAL_LINES! gtr 0 (
        set /a OVERALL=100*COVERED_LINES/TOTAL_LINES
        echo   ИТОГО: ~!OVERALL!%% строк ^(покрыто ~!COVERED_LINES! из !TOTAL_LINES!^)
        >>"%COV_FILE%" echo ----------------------------------------
        >>"%COV_FILE%" echo   ИТОГО: ~!OVERALL!%% строк
    ) else (
        echo   ИТОГО: покрытие недоступно
        >>"%COV_FILE%" echo ----------------------------------------
        >>"%COV_FILE%" echo   ИТОГО: покрытие недоступно
    )
)
echo ========================================
echo.

echo [6/6] Генерация отчёта...
echo.
(
    echo ========================================
    echo   ОТЧЁТ О ПРОХОЖДЕНИИ ТЕСТОВ
    echo ========================================
    echo Дата выполнения: %DAY%.%MONTH%.%YEAR% %HOUR%:%MINUTE%:%SECOND%
    echo ========================================
    echo.
    type "%REPORT_NAME%"
    echo.
    echo ========================================
    if exist "%COV_FILE%" type "%COV_FILE%"
    echo ========================================
    if %TEST_EXIT_CODE% equ 0 (
        echo ИТОГ: ВСЕ ТЕСТЫ ПРОЙДЕНЫ УСПЕШНО
    ) else (
        echo ИТОГ: НЕКОТОРЫЕ ТЕСТЫ НЕ ПРОЙДЕНЫ ^(код: %TEST_EXIT_CODE%^)
    )
    echo ========================================
) > "temp_report.txt"
move /y "temp_report.txt" "%REPORT_NAME%" >nul
type "%REPORT_NAME%"
echo.
echo ========================================
echo   ИНФОРМАЦИЯ ОБ ОТЧЁТЕ
echo ========================================
echo Файл отчёта сохранён:
echo   %CD%\%REPORT_NAME%
echo ========================================
cd ..
echo.
if %TEST_EXIT_CODE% equ 0 (
    echo [УСПЕХ] Все тесты пройдены!
) else (
    echo [ОШИБКА] Некоторые тесты не пройдены!
    echo Код завершения: %TEST_EXIT_CODE%
)
echo ========================================
echo.
pause
exit /b %TEST_EXIT_CODE%