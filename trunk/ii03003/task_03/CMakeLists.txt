cmake_minimum_required(VERSION 3.21)
project(OTIS_Task03_ii03003 LANGUAGES CXX)
include(CTest)
add_subdirectory(src)
if(BUILD_TESTING)
    find_package(GTest 1.15 CONFIG QUIET)
    if(NOT TARGET GTest::gtest_main)
        include(FetchContent)
        set(gtest_force_shared_crt ON CACHE BOOL "Use shared MSVC runtime")
        FetchContent_Declare(googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.15.2
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(googletest)
    endif()
    add_executable(otis_ii03003_pid_tests test/test_pid.cpp)
    target_link_libraries(otis_ii03003_pid_tests PRIVATE otis_ii03003_pid_core GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(otis_ii03003_pid_tests)
endif()

