cmake_minimum_required(VERSION 3.16)
project(ii02926_task_03 LANGUAGES CXX)

# Стандарт языка: тот же, что в ЛР №2 (модели используют C++17).
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Сборку тестов можно отключить: cmake -DOTIS03_BUILD_TESTS=OFF ..
option(OTIS03_BUILD_TESTS "Build Google Test suite for task_03" ON)

add_subdirectory(src)

if(OTIS03_BUILD_TESTS)
    enable_testing()

    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.15.2
        GIT_SHALLOW    TRUE
    )
    # На Windows не смешиваем разные CRT между тестами и gtest.
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_subdirectory(test)
endif()

option(OTIS03_BUILD_DOCS "Build Doxygen documentation for task_03" ON)
if(OTIS03_BUILD_DOCS)
    find_package(Doxygen QUIET)
    if(DOXYGEN_FOUND)
        add_custom_target(ii02926_task_03_docs ALL
            COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            COMMENT "Generating Doxygen documentation for task_03"
            VERBATIM
        )
    endif()
endif()
