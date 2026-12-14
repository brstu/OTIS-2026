# Модели и анализатор устойчивости берутся из ЛР №2 напрямую, без копирования.
get_filename_component(TASK02_SRC_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/../../task_02/src" ABSOLUTE)

# Ядро ЛР №3: ПИД, замкнутый контур, диалоги + нужные .cpp из ЛР №2.
add_library(ii02926_task_03_core STATIC
    PidController.cpp
    ClosedLoop.cpp
    PlantMenu.cpp
    ${TASK02_SRC_DIR}/StabilityAnalyzer.cpp
    ${TASK02_SRC_DIR}/ConsoleInput.cpp
)

# Заголовки: свои (PidController.h, ...) и из ЛР №2 (Model*.h, ConsoleInput.h).
target_include_directories(ii02926_task_03_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${TASK02_SRC_DIR}"
)
target_compile_features(ii02926_task_03_core PUBLIC cxx_std_17)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(ii02926_task_03_core PRIVATE -Wall -Wextra)
endif()

add_executable(ii02926_task_03 main.cpp)
target_link_libraries(ii02926_task_03 PRIVATE ii02926_task_03_core)
