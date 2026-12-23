cmake_minimum_required(VERSION 3.24)
project(task_02_ii03023 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

set(TASK01_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../task_01/src")
set(TASK02_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")

include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(run_unit_tests
    "${CMAKE_CURRENT_SOURCE_DIR}/test/test_models.cpp"
    "${TASK02_SRC_DIR}/StabilityAnalyzer.cpp"
    "${TASK02_SRC_DIR}/SignalSimulator.cpp"
    "${TASK01_SRC_DIR}/Model1_6.cpp"
    "${TASK01_SRC_DIR}/Model2_10.cpp"
    "${TASK01_SRC_DIR}/Model3_4.cpp"
)

target_include_directories(run_unit_tests PRIVATE
    "${TASK02_SRC_DIR}"
    "${TASK01_SRC_DIR}"
)

target_link_libraries(run_unit_tests PRIVATE
    GTest::gtest_main
    GTest::gmock_main
)

include(GoogleTest)
gtest_discover_tests(run_unit_tests)