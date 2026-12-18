include(GoogleTest)

add_executable(ii03009_unit_tests
    test_models.cpp
    test_stability.cpp
    test_signals.cpp
)

target_link_libraries(ii03009_unit_tests PRIVATE GTest::gtest_main ii03009_ModelLibrary)
gtest_discover_tests(ii03009_unit_tests)