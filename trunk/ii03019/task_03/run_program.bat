@echo off
chcp 65001 >nul
title task_03 - Запуск программы

if not exist build\src\task3_app.exe (
    echo Программа не собрана! Сначала запустите run_all.bat.
    pause & exit /b 1
)

build\src\task3_app.exe

if exist graph.png start "" graph.png
pause