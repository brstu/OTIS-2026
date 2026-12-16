cmake_minimum_required(VERSION 3.14)
project(task_03_pid VERSION 1.0 LANGUAGES CXX)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

# Библиотека ядра (модели, ПИД-регулятор, симулятор)
add_library(pid_core STATIC
    src/model11.cpp
    src/model28.cpp
    src/model36.cpp
    src/pid_controller.cpp
    src/simulator.cpp
)
target_include_directories(pid_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Основной исполняемый файл
add_executable(task_03_sim src/main.cpp)
target_link_libraries(task_03_sim PRIVATE pid_core)

# Подключение Google Test
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(run_tests test/test_pid.cpp)
target_link_libraries(run_tests PRIVATE pid_core GTest::gtest_main)
