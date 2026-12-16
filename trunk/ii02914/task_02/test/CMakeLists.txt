# Модульные тесты (Google Test + Google Mock). Подключается из task_02/CMakeLists.txt.
add_executable(otis_ii02915_task02_tests
    test_models.cpp
    test_models_param.cpp
    test_stability.cpp
    test_input_signals.cpp
    test_simulator_mock.cpp
    test_invariants.cpp
)
target_link_libraries(otis_ii02915_task02_tests PRIVATE
    otis_ii02915_task02_core
    GTest::gtest
    GTest::gmock
    GTest::gtest_main
)
set_target_properties(otis_ii02915_task02_tests PROPERTIES OUTPUT_NAME unit_tests)

add_test(NAME unit_tests COMMAND otis_ii02915_task02_tests)

# Инструментация тестов нужна, чтобы inline-код из заголовков (Model.h) считался корректно;
# сами файлы тестов исключаются из отчёта gcovr фильтром.
if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(otis_ii02915_task02_tests PRIVATE --coverage -O0 -g)
endif()
