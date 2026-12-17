cmake_minimum_required(VERSION 3.16)
project(ii02919_task_03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)
include(FetchContent)

add_executable(task_03
    src/main.cpp
    src/PIDController.cpp
    src/Plant.cpp
    src/Simulation.cpp
)
target_include_directories(task_03 PRIVATE src)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(unit_tests test/PIDTests.cpp src/PIDController.cpp src/Plant.cpp src/Simulation.cpp)
target_include_directories(unit_tests PRIVATE src)
target_link_libraries(unit_tests PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(unit_tests DISCOVERY_TIMEOUT 30)
