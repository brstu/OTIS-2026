# Модульные тесты Google Test / Google Mock.
add_executable(otis_tests
    test_model1_1.cpp
    test_model2_5.cpp
    test_model3_9.cpp
    test_signals.cpp
    test_simulator.cpp
    test_models.cpp
    test_stability.cpp
    test_parametrized.cpp
)

target_link_libraries(otis_tests PRIVATE
    otis_lab2_ii02922_core
    GTest::gtest
    GTest::gmock
    GTest::gtest_main
)

target_compile_options(otis_tests PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall;-Wextra;-Wpedantic>
)

# Один тестовый бинарник, ctest запускает его целиком.
add_test(NAME otis_tests COMMAND otis_tests)

set_target_properties(otis_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
foreach(config ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER "${config}" CONFIG_UPPER)
    set_target_properties(otis_tests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/bin"
    )
endforeach()
