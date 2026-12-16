cmake_minimum_required(VERSION 3.20)

project(task_03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# CMake >= 3.24: время файлов из архива = время распаковки (убирает предупреждение CMP0135)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

# GoogleTest на MinGW не собирается в строгом режиме -std=c++17 (нет POSIX-функций),
# поэтому только для него включаем GNU-расширения
set(CMAKE_CXX_EXTENSIONS ON)
FetchContent_MakeAvailable(googletest)
set(CMAKE_CXX_EXTENSIONS OFF)

# Модели объектов управления берутся из лабораторной работы №1 без копирования файлов
set(TASK01_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../task_01/src")

# Библиотека: ПИД-регулятор, объекты управления, цикл управления, метрики, экспорт
add_library(pid_lib STATIC
    ${TASK01_SRC_DIR}/Model1_10.cpp
    ${TASK01_SRC_DIR}/Model2_2.cpp
    ${TASK01_SRC_DIR}/Model3_4.cpp
    src/PidController.cpp
    src/Plant.cpp
    src/ControlLoop.cpp
    src/Metrics.cpp
    src/CsvExport.cpp
)

target_include_directories(pid_lib PUBLIC
    ${TASK01_SRC_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(MSVC)
    target_compile_options(pid_lib PRIVATE /W4)
else()
    target_compile_options(pid_lib PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Основная программа (интерактивная)
add_executable(task_03 src/main.cpp)
target_link_libraries(task_03 PRIVATE pid_lib)

# Утилита инженерного анализа: настройка регулятора, таблицы для отчёта
add_executable(task_03_tuning src/tuning.cpp)
target_link_libraries(task_03_tuning PRIVATE pid_lib)

# Модульные тесты (Google Test + Google Mock)
enable_testing()

add_executable(unit_tests
    test/test_pid.cpp
    test/test_plant.cpp
    test/test_loop.cpp
)
# gmock_main уже содержит gtest и функцию main
target_link_libraries(unit_tests PRIVATE
    pid_lib
    GTest::gmock_main
)

include(GoogleTest)
gtest_discover_tests(unit_tests)
