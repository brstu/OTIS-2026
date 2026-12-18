cmake_minimum_required(VERSION 3.16)

project(task_03_ii03008 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

add_subdirectory(src)

add_executable(task_03_tests test/test_task03.cpp)
target_link_libraries(task_03_tests PRIVATE task_03_core)

add_test(NAME task_03_tests COMMAND task_03_tests)

configure_file(plot.py plot.py COPYONLY)
