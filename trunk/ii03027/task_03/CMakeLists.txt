cmake_minimum_required(VERSION 3.14)
project(PID_Simulation VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_library(pid_lib STATIC
    src/pid.cpp
    src/plant.cpp
)
target_include_directories(pid_lib PUBLIC src)

add_executable(pid_app src/main.cpp)
target_link_libraries(pid_app PRIVATE pid_lib)

enable_testing()
add_executable(pid_tests test/test_pid.cpp)
target_link_libraries(pid_tests PRIVATE pid_lib GTest::gtest GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(pid_tests)