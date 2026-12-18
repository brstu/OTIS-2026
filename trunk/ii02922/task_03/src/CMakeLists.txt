# Ядро ЛР3: ПИД-регулятор, симулятор замкнутого контура и автонастройка.
# Математические модели варианта 11 переиспользуются из ЛР1 (task_01/src)
# без изменения исходных файлов лабораторных №1 и №2.
set(TASK01_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src")

if(NOT EXISTS "${TASK01_SRC_DIR}/Model1_1.cpp")
    message(FATAL_ERROR
        "Не найдены модели ЛР1 в ${TASK01_SRC_DIR}. "
        "Ожидается структура Savko_LR1_task_01/task_01/src рядом с task_03.")
endif()

add_library(otis_lab3_ii02922_core STATIC
    PIDController.cpp
    Simulation.cpp
    AutoTuner.cpp
    "${TASK01_SRC_DIR}/Model1_1.cpp"
    "${TASK01_SRC_DIR}/Model2_5.cpp"
    "${TASK01_SRC_DIR}/Model3_9.cpp"
    "${TASK01_SRC_DIR}/StabilityAnalyzer.cpp"
)

target_include_directories(otis_lab3_ii02922_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${TASK01_SRC_DIR}"
)

if(MSVC)
    target_compile_options(otis_lab3_ii02922_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(otis_lab3_ii02922_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(otis_lab3_ii02922 main.cpp)
target_link_libraries(otis_lab3_ii02922 PRIVATE otis_lab3_ii02922_core)

set_target_properties(otis_lab3_ii02922 PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(otis_lab3_ii02922 PRIVATE /W4 /utf-8)
else()
    target_compile_options(otis_lab3_ii02922 PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Исполняемые файлы складываются в <build>/bin для любого генератора.
set_target_properties(otis_lab3_ii02922 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
foreach(config ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER "${config}" CONFIG_UPPER)
    set_target_properties(otis_lab3_ii02922 PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/bin"
    )
endforeach()
