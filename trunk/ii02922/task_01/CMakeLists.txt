cmake_minimum_required(VERSION 3.16)

project(otis_lab1_ii02922 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OTIS_BUILD_TESTS "Собирать модульные тесты Google Test" ON)

add_subdirectory(src)

if(OTIS_BUILD_TESTS)
    enable_testing()

    # Google Test: сначала локальная копия (third_party или соседняя ЛР2),
    # и только при её отсутствии — загрузка FetchContent.
    set(GTEST_SOURCE_DIR "")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/googletest/CMakeLists.txt")
        set(GTEST_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/googletest")
    elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../task_02/third_party/googletest/CMakeLists.txt")
        set(GTEST_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../task_02/third_party/googletest")
    endif()

    if(NOT GTEST_SOURCE_DIR STREQUAL "")
        message(STATUS "Google Test: ${GTEST_SOURCE_DIR}")
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        set(BUILD_GMOCK ON CACHE BOOL "" FORCE)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        add_subdirectory("${GTEST_SOURCE_DIR}"
                         "${CMAKE_BINARY_DIR}/googletest-build"
                         EXCLUDE_FROM_ALL)
    else()
        include(FetchContent)
        if(POLICY CMP0135)
            cmake_policy(SET CMP0135 NEW)
        endif()
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        set(BUILD_GMOCK ON CACHE BOOL "" FORCE)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.16.0.zip
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    add_subdirectory(test)
endif()
