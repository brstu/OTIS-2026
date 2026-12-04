cmake_minimum_required(VERSION 3.14)
project(task3_ii03018)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(task3_ii03018
    main.cpp
    Models.cpp
    Models.h
    PidController.cpp
    PidController.h
    model_standard.h
)

add_executable(pid_app ALIAS task3_ii03018)

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../test/test_pid.cpp")
    add_executable(unit_tests
        ../test/test_pid.cpp
        Models.cpp
        Models.h
        PidController.cpp
        PidController.h
        model_standard.h
    )
    target_link_libraries(unit_tests PRIVATE GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(unit_tests)
endif()
