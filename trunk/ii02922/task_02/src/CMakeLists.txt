# Библиотека с бизнес-логикой (модели, сигналы, симулятор, анализ
# устойчивости). Модульные тесты линкуются с ней и проверяют её напрямую.
# Имя уникально в пределах всего репозитория: корневой CMakeLists.txt
# подключает src/ всех вариантов и лабораторных в одном проекте.
add_library(otis_lab2_ii02922_core STATIC
    Models.cpp
    InputSignal.cpp
    Model1_1.cpp
    Model2_5.cpp
    Model3_9.cpp
    Simulator.cpp
    StabilityAnalyzer.cpp
)

target_include_directories(otis_lab2_ii02922_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

if(MSVC)
    target_compile_options(otis_lab2_ii02922_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(otis_lab2_ii02922_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(otis_lab2_ii02922 main.cpp)
target_link_libraries(otis_lab2_ii02922 PRIVATE otis_lab2_ii02922_core)

set_target_properties(otis_lab2_ii02922 PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(otis_lab2_ii02922 PRIVATE /W4 /utf-8)
else()
    target_compile_options(otis_lab2_ii02922 PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Единый каталог с exe: <build>/bin (в т.ч. для многоконфигурационного Visual Studio).
set_target_properties(otis_lab2_ii02922 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
foreach(config ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER "${config}" CONFIG_UPPER)
    set_target_properties(otis_lab2_ii02922 PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/bin"
    )
endforeach()
