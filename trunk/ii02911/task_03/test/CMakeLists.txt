include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(pid_sim_tests test_pid_and_plants.cpp)
target_link_libraries(pid_sim_tests PRIVATE pid_sim_lib GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(pid_sim_tests)
