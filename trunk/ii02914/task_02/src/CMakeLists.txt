# Ядро программы ЛР2 + приложение.
# Файл самодостаточный: его можно подключать и из корневого CMakeLists.txt репозитория
# (add_subdirectory(trunk/ii0xxyy/task_02/src)), и из task_02/CMakeLists.txt.
# Имена целей уникальны (префикс otis_ii02915_), чтобы не конфликтовать с другими студентами.

# Модели и генератор сигналов берутся из ЛР1 без копирования исходников
set(OTIS_II02915_TASK01_SRC "${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src")
if(NOT EXISTS "${OTIS_II02915_TASK01_SRC}/Model.h")
    message(FATAL_ERROR
        "Не найден каталог ЛР1: ${OTIS_II02915_TASK01_SRC}\n"
        "ЛР2 переиспользует модели из trunk/<папка>/task_01/src - они должны лежать рядом с task_02.")
endif()

add_library(otis_ii02915_task02_core STATIC
    ${OTIS_II02915_TASK01_SRC}/InputSignal.cpp
    ${OTIS_II02915_TASK01_SRC}/Model1_9.cpp
    ${OTIS_II02915_TASK01_SRC}/Model2_3.cpp
    ${OTIS_II02915_TASK01_SRC}/Model3_7.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Simulator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/StabilityAnalyzer.cpp
)
target_include_directories(otis_ii02915_task02_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${OTIS_II02915_TASK01_SRC}
)
target_compile_features(otis_ii02915_task02_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(otis_ii02915_task02_core PRIVATE /W4)
else()
    target_compile_options(otis_ii02915_task02_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Покрытие кода (gcov) - включается флагом -DENABLE_COVERAGE=ON
if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(otis_ii02915_task02_core PRIVATE --coverage -O0 -g)
    target_link_options(otis_ii02915_task02_core PUBLIC --coverage)
endif()

# Приложение (консольная симуляция с проверкой устойчивости)
add_executable(otis_ii02915_task02_app main.cpp)
target_link_libraries(otis_ii02915_task02_app PRIVATE otis_ii02915_task02_core)
set_target_properties(otis_ii02915_task02_app PROPERTIES OUTPUT_NAME task_02)
