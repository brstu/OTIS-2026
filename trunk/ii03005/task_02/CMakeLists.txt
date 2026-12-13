cmake_minimum_required(VERSION 3.20)
project(ii03005_task_02 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_COVERAGE "Enable GCC gcov coverage instrumentation" ON)
option(FETCH_GTEST "Download GoogleTest when it is not installed" ON)

set(TASK01_SRC "${CMAKE_CURRENT_SOURCE_DIR}/../task_01/src")

if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

include(CTest)
find_package(GTest CONFIG QUIET)
if(BUILD_TESTING AND NOT GTest_FOUND AND FETCH_GTEST)
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

# Reuse the exact implementation files from task_01; no model/signal copies in task_02.
add_library(task_models
    "${TASK01_SRC}/Model1_8.cpp"
    "${TASK01_SRC}/Model2_3.cpp"
    "${TASK01_SRC}/Model3_3.cpp"
    "${TASK01_SRC}/InputSignal.cpp"
    src/StabilityAnalyzer.cpp)
target_include_directories(task_models PUBLIC "${TASK01_SRC}" "${CMAKE_CURRENT_SOURCE_DIR}/src")

add_executable(task_02 src/main.cpp)
target_link_libraries(task_02 PRIVATE task_models)

if(BUILD_TESTING)
    if(NOT TARGET GTest::gtest_main)
        message(FATAL_ERROR "GoogleTest was not found. Install GoogleTest or set FETCH_GTEST=ON.")
    endif()
    add_executable(task_02_tests test/model_tests.cpp test/stability_tests.cpp test/signal_tests.cpp)
    target_link_libraries(task_02_tests PRIVATE task_models GTest::gtest_main GTest::gmock)
    include(GoogleTest)
    gtest_discover_tests(task_02_tests)
endif()
