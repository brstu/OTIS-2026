cmake_minimum_required(VERSION 3.20)

project(ii03013_task_03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# CMake >= 3.24: время файлов из архива = время распаковки (убирает предупреждение CMP0135)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

if(NOT TARGET GTest::gmock_main)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

    set(CMAKE_CXX_EXTENSIONS ON)
    FetchContent_MakeAvailable(googletest)
    set(CMAKE_CXX_EXTENSIONS OFF)
endif()

# Модели объектов управления берутся из лабораторной работы №1 без копирования файлов
set(TASK01_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src")

# Библиотека: ПИД-регулятор, объекты управления, цикл управления, метрики, экспорт
add_library(ii03013_pid_lib STATIC
    ${TASK01_SRC_DIR}/Model1_10.cpp
    ${TASK01_SRC_DIR}/Model2_2.cpp
    ${TASK01_SRC_DIR}/Model3_4.cpp
    PidController.cpp
    Plant.cpp
    ControlLoop.cpp
    Metrics.cpp
    CsvExport.cpp
)

target_include_directories(ii03013_pid_lib PUBLIC
    ${TASK01_SRC_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if(MSVC)
    target_compile_options(ii03013_pid_lib PRIVATE /W4)
else()
    target_compile_options(ii03013_pid_lib PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Основная программа (интерактивная)
add_executable(ii03013_task_03 main.cpp)
target_link_libraries(ii03013_task_03 PRIVATE ii03013_pid_lib)
set_target_properties(ii03013_task_03 PROPERTIES
    OUTPUT_NAME "task_03"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

# Утилита инженерного анализа: настройка регулятора, таблицы для отчёта
add_executable(ii03013_task_03_tuning tuning.cpp)
target_link_libraries(ii03013_task_03_tuning PRIVATE ii03013_pid_lib)
set_target_properties(ii03013_task_03_tuning PROPERTIES
    OUTPUT_NAME "task_03_tuning"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

# Модульные тесты (Google Test + Google Mock)
enable_testing()

add_executable(ii03013_task_03_tests
    ../test/test_pid.cpp
    ../test/test_plant.cpp
    ../test/test_loop.cpp
)
target_link_libraries(ii03013_task_03_tests PRIVATE
    ii03013_pid_lib
    GTest::gmock_main
)
set_target_properties(ii03013_task_03_tests PROPERTIES
    OUTPUT_NAME "unit_tests"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

include(GoogleTest)
gtest_discover_tests(ii03013_task_03_tests)