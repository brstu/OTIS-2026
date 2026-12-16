cmake_minimum_required(VERSION 3.14)
project(task_03_pid_ii03024 VERSION 1.0 LANGUAGES CXX)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

set(CORE_TARGET pid_core_ii03024)
set(SIM_TARGET task_03_sim_ii03024)
set(TEST_TARGET run_tests_ii03024)

# Библиотека ядра (модели, ПИД-регулятор, симулятор)
add_library(${CORE_TARGET} STATIC
    model11.cpp
    model28.cpp
    model36.cpp
    pid_controller.cpp
    simulator.cpp
)
target_include_directories(${CORE_TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Основной исполняемый файл
add_executable(${SIM_TARGET} main.cpp)
target_link_libraries(${SIM_TARGET} PRIVATE ${CORE_TARGET})

# Подключение Google Test (подключаем один раз, если ещё не подключён в корневом проекте)
if(NOT TARGET GTest::gtest_main)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

add_executable(${TEST_TARGET} ../test/test_pid.cpp)
target_link_libraries(${TEST_TARGET} PRIVATE ${CORE_TARGET} GTest::gtest_main)
