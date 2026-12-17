cmake_minimum_required(VERSION 3.16)

project(otis_lab2_ii02922 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OTIS_BUILD_TESTS "Собирать модульные тесты (Google Test)" ON)
option(OTIS_ENABLE_COVERAGE "Включить инструментарий покрытия gcov" OFF)

if(OTIS_ENABLE_COVERAGE)
    if(MSVC)
        message(WARNING
            "OTIS_ENABLE_COVERAGE=ON поддерживается только GCC/Clang (gcov). "
            "Для MSVC покрытие отключено.")
    else()
        add_compile_options(--coverage -O0 -g)
        add_link_options(--coverage)
    endif()
endif()

add_subdirectory(src)

if(OTIS_BUILD_TESTS)
    enable_testing()

    # Google Test: локальная копия в third_party, иначе загрузка через
    # FetchContent (нужен доступ в сеть).
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/googletest/CMakeLists.txt")
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        set(BUILD_GMOCK ON CACHE BOOL "" FORCE)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        add_subdirectory(third_party/googletest EXCLUDE_FROM_ALL)
    else()
        include(FetchContent)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.16.0.zip
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    add_subdirectory(test)
endif()
