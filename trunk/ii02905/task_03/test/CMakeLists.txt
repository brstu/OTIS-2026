
include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/heads/main.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(googletest)

add_executable(test_pid
    test_pid.cpp
    test_simulation.cpp
)

target_link_libraries(test_pid
    PRIVATE
    pid_core
    GTest::gtest_main
)

include(GoogleTest)

add_test(NAME PIDControllerTests COMMAND test_pid)
