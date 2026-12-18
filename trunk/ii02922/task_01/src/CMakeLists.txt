# Ядро ЛР1: модели объекта управления, сигналы, симулятор и анализ
# устойчивости. Вынесено в статическую библиотеку, чтобы её могли
# использовать и основная программа, и модульные тесты.
add_library(otis_lab1_ii02922_core STATIC
    InputSignal.cpp
    SignalFactory.cpp
    Model1_1.cpp
    Model2_5.cpp
    Model3_9.cpp
    ModelFactory.cpp
    SimulationTable.cpp
    Simulator.cpp
    OutputPathSanitizer.cpp
    TablePrinter.cpp
    TableFileWriter.cpp
    StabilityAnalyzer.cpp
)

target_include_directories(otis_lab1_ii02922_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

if(MSVC)
    target_compile_options(otis_lab1_ii02922_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(otis_lab1_ii02922_core PRIVATE
        -Wall -Wextra -Wpedantic)
endif()

add_executable(otis_lab1_ii02922 main.cpp)
target_link_libraries(otis_lab1_ii02922 PRIVATE otis_lab1_ii02922_core)

set_target_properties(otis_lab1_ii02922 PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(otis_lab1_ii02922 PRIVATE /W4 /utf-8)
else()
    target_compile_options(otis_lab1_ii02922 PRIVATE
        -Wall -Wextra -Wpedantic)
endif()

# Исполняемый файл кладётся в <build>/bin для любого генератора
# (в т.ч. для многоконфигурационного Visual Studio).
set_target_properties(otis_lab1_ii02922 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
foreach(config ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER "${config}" CONFIG_UPPER)
    set_target_properties(otis_lab1_ii02922 PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/bin"
    )
endforeach()
