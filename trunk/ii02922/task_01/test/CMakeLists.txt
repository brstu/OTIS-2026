# Модульные тесты ЛР1 на Google Test / Google Mock.
add_executable(otis_lab1_ii02922_tests
    test_models.cpp
    test_signals.cpp
    test_factories.cpp
    test_simulator.cpp
    test_stability.cpp
    test_parametrized.cpp
)

target_link_libraries(otis_lab1_ii02922_tests PRIVATE
    otis_lab1_ii02922_core
    GTest::gtest
    GTest::gmock
    GTest::gtest_main
)

target_compile_features(otis_lab1_ii02922_tests PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(otis_lab1_ii02922_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(otis_lab1_ii02922_tests PRIVATE
        -Wall -Wextra -Wpedantic)
endif()

# Исполняемый файл тестов кладётся в <build>/bin рядом с программой.
set_target_properties(otis_lab1_ii02922_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
foreach(config ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER "${config}" CONFIG_UPPER)
    set_target_properties(otis_lab1_ii02922_tests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/bin"
    )
endforeach()

add_test(NAME otis_lab1_ii02922_tests COMMAND otis_lab1_ii02922_tests)
