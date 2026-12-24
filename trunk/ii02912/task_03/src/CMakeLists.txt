cmake_minimum_required(VERSION 3.14)
project(ii02912_task_03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ii02912_task_03_pid_sim main.cpp)
target_include_directories(ii02912_task_03_pid_sim PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(ii02912_task_03_pid_sim PRIVATE
  PLOT_SCRIPT="${CMAKE_CURRENT_SOURCE_DIR}/plot.py")

if(NOT TARGET GTest::gtest_main)
  find_package(GTest QUIET)
endif()
if(NOT TARGET GTest::gtest_main)
  include(FetchContent)
  FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
  FetchContent_MakeAvailable(googletest)
endif()

enable_testing()
add_executable(ii02912_task_03_tests ../test/test_pid.cpp)
target_include_directories(ii02912_task_03_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ii02912_task_03_tests PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(ii02912_task_03_tests TEST_PREFIX ii02912_task_03.)
