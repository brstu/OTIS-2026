
cmake_minimum_required(VERSION 3.14)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Основная программа
add_executable(pid_sim main.cpp)

target_include_directories(pid_sim PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(pid_sim PRIVATE
    PLOT_SCRIPT="${CMAKE_CURRENT_SOURCE_DIR}/plot.py"
)

# Тесты
enable_testing()

include(FetchContent)

set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

find_package(GTest QUIET)

if(NOT GTest_FOUND)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    FetchContent_MakeAvailable(googletest)
endif()

add_executable(pid_tests ../test/test_pid.cpp)

target_include_directories(pid_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(pid_tests PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(pid_tests)

if(MSVC)
    target_compile_options(pid_sim PRIVATE /W4 /utf-8)
    target_compile_options(pid_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(pid_sim PRIVATE -Wall -Wextra)
    target_compile_options(pid_tests PRIVATE -Wall -Wextra)
endif()
