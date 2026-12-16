cmake_minimum_required(VERSION 3.14)
project(pid_lab3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(pidlib src/plant.cpp src/pid.cpp src/simulation.cpp src/cli.cpp src/plot.cpp src/interactive.cpp)
target_include_directories(pidlib PUBLIC src)

add_executable(pid_sim src/main.cpp)
target_link_libraries(pid_sim PRIVATE pidlib)

# ---- Google Test ----
include(FetchContent)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(pid_tests test/test_main.cpp)
target_link_libraries(pid_tests PRIVATE pidlib GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(pid_tests)
