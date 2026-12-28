cmake_minimum_required(VERSION 3.15)
project(ii02927_task_03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(ii02927_task_03
    main.cpp
    models.h
    PIDController.h
    Simulation.h
)

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(test_task3
    ../test/test_pid.cpp
    models.h
    PIDController.h
    Simulation.h
)

target_include_directories(test_task3 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(test_task3
    PRIVATE
    GTest::gtest_main
    GTest::gmock
)

include(GoogleTest)
gtest_discover_tests(test_task3)