include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(task_02_tests_ii03009
    test_models.cpp
    test_stability.cpp
    test_signals.cpp
)
target_link_libraries(task_02_tests_ii03009
    PRIVATE
        models_ii03009
        GTest::gtest_main
)
target_include_directories(task_02_tests_ii03009 PRIVATE ${CMAKE_SOURCE_DIR}/src)

include(GoogleTest)
gtest_discover_tests(task_02_tests_ii03009)
