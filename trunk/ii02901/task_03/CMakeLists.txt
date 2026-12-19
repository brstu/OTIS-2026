cmake_minimum_required(VERSION 3.14)
project(task_03)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()

include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG release-1.12.1
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_library(task03_lib
    src/model.cpp
    src/pid_controller.cpp
)
target_include_directories(task03_lib PUBLIC src)

add_executable(ii02901_task03 src/main.cpp)
target_link_libraries(ii02901_task03 PRIVATE task03_lib)

add_executable(test_pid test/test_pid.cpp)
target_link_libraries(test_pid PRIVATE task03_lib gtest gtest_main)

include(GoogleTest)
gtest_discover_tests(test_pid)