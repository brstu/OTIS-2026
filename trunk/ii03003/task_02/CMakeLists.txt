cmake_minimum_required(VERSION 3.21)
project(OTIS_Task02_ii03003 LANGUAGES CXX)

include(CTest)
option(OTIS_COVERAGE "Measure coverage of the model library with GCC" OFF)
add_subdirectory(src)

if(BUILD_TESTING)
    find_package(GTest 1.15 CONFIG QUIET)
    if(NOT TARGET GTest::gmock OR NOT TARGET GTest::gtest_main)
        include(FetchContent)
        set(gtest_force_shared_crt ON CACHE BOOL "Use the shared MSVC runtime")
        FetchContent_Declare(googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.15.2
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(googletest)
    endif()
    add_executable(otis_ii03003_tests test/test_models.cpp test/test_stability.cpp)
    target_link_libraries(otis_ii03003_tests PRIVATE otis_ii03003_task02_models
        GTest::gtest_main GTest::gmock)
    include(GoogleTest)
    gtest_discover_tests(otis_ii03003_tests DISCOVERY_MODE PRE_TEST NO_PRETTY_VALUES)
    add_test(NAME ConsoleStability
        COMMAND ${CMAKE_COMMAND} "-DAPP=$<TARGET_FILE:otis_ii03003_task02>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/test/check_console.cmake")
endif()

