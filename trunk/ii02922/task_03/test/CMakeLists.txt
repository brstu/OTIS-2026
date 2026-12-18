# Модульные тесты ЛР3 на Google Test.
# Цель otis_lab3_ii02922_tests компоновывается с ядром otis_lab3_ii02922_core и GTest.

add_executable(otis_lab3_ii02922_tests
    test_pid.cpp
    test_simulation.cpp
    test_autotuner.cpp
    test_closed_loop.cpp
)

target_link_libraries(otis_lab3_ii02922_tests PRIVATE
    otis_lab3_ii02922_core
    GTest::gtest
    GTest::gtest_main
)

target_compile_features(otis_lab3_ii02922_tests PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(otis_lab3_ii02922_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(otis_lab3_ii02922_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Исполняемый файл тестов кладётся в <build>/bin рядом с основной программой.
set_target_properties(otis_lab3_ii02922_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
foreach(config ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER "${config}" CONFIG_UPPER)
    set_target_properties(otis_lab3_ii02922_tests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/bin"
    )
endforeach()

add_test(NAME otis_lab3_ii02922_tests COMMAND otis_lab3_ii02922_tests)
