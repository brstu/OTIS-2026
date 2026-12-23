add_executable(ii03023_task_03_tests
    test_plants.cpp
    test_regulator.cpp
    test_runner.cpp
)

target_link_libraries(ii03023_task_03_tests PRIVATE
    ii03023_task_03_lib
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(ii03023_task_03_tests)
