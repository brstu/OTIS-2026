# Тесты линкуются с ядром, поэтому видят и PidController, и модели из ЛР №2.
add_executable(ii02926_task_03_tests
    test_pid.cpp
)
target_link_libraries(ii02926_task_03_tests PRIVATE
    ii02926_task_03_core
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(ii02926_task_03_tests)
