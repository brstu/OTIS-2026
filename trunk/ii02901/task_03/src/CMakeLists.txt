cmake_minimum_required(VERSION 3.14)
project(ii02901_task03 CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


add_library(ii02901_task03_lib model.cpp pid_controller.cpp)
target_include_directories(ii02901_task03_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(ii02901_task03 main.cpp)
target_link_libraries(ii02901_task03 PRIVATE ii02901_task03_lib)


if(NOT TARGET gtest)
  include(FetchContent)
  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/release-1.12.1.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  )
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
endif()


enable_testing()
add_executable(ii02901_test_pid ../test/test_pid.cpp)
target_link_libraries(ii02901_test_pid PRIVATE ii02901_task03_lib gtest gtest_main)
include(GoogleTest)
gtest_discover_tests(ii02901_test_pid)