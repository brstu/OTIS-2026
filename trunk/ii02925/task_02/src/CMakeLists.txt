cmake_minimum_required(VERSION 3.15)
project(task_02_ii02925 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(task_02_lib_ii02925 STATIC
    Model.h
    ISignalSource.h
    LinearModels.h
    LinearModels.cpp
    NonLinearModels.h
    NonLinearModels.cpp
    DiffEquations.h
    DiffEquations.cpp
    StabilityAnalyzer.h
    StabilityAnalyzer.cpp
    Simulation.h
    Simulation.cpp
)

target_include_directories(task_02_lib_ii02925 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(task_02_ii02925 main.cpp)
target_link_libraries(task_02_ii02925 PRIVATE task_02_lib_ii02925)

# Локальная сборка тестов (не выполняется при общей сборке репозитория на GitHub)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    enable_testing()

    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(task_02_tests_ii02925
        ../test/test_models.cpp
    )
    target_link_libraries(task_02_tests_ii02925 PRIVATE
        task_02_lib_ii02925
        GTest::gtest_main
        GTest::gmock
    )

    add_test(NAME task_02_tests_ii02925 COMMAND task_02_tests_ii02925)
endif()