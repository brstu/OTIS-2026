cmake_minimum_required(VERSION 3.15)
project(task_03_ii02925 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(task_03_lib_ii02925 STATIC
    ControlPlant.h
    PlantModels.h
    PlantModels.cpp
    PidRegulator.h
    PidRegulator.cpp
    ClosedLoopSimulator.h
    ClosedLoopSimulator.cpp
)

target_include_directories(task_03_lib_ii02925 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(task_03_ii02925 main.cpp)
target_link_libraries(task_03_ii02925 PRIVATE task_03_lib_ii02925)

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

    add_executable(task_03_tests_ii02925
        ../test/test_pid.cpp
    )
    target_link_libraries(task_03_tests_ii02925 PRIVATE
        task_03_lib_ii02925
        GTest::gtest_main
    )

    add_test(NAME task_03_tests_ii02925 COMMAND task_03_tests_ii02925)
endif()