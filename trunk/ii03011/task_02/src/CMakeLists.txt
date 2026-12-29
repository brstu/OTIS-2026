cmake_minimum_required(VERSION 3.14)
project(task_02 CXX)
set(CMAKE_CXX_STANDARD 17)

# корень проекта (task_02) на уровень выше src
get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

add_library(ii03011_task_02_core
    Model.cpp
    StabilityAnalyzer.cpp
    ../../task_01/src/Input.cpp
)


target_include_directories(ii03011_task_02_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(ii03011_task_02_core PRIVATE --coverage -O0)
target_link_libraries(ii03011_task_02_core PUBLIC --coverage)

add_executable(ii03011_task_02_app main.cpp)
target_link_libraries(ii03011_task_02_app ii03011_task_02_core)

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(ii03011_task_02_tests
    ${ROOT}/test/test_models.cpp
    ${ROOT}/test/test_stability.cpp)
target_link_libraries(ii03011_task_02_tests ii03011_task_02_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(ii03011_task_02_tests)
