# Reuse the model implementations from Lab 1 instead of maintaining copies in Lab 2.
set(LAB1_MODEL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../task01/src")

add_library(task02_ii02907_core
    "${LAB1_MODEL_DIR}/Model15.cpp"
    "${LAB1_MODEL_DIR}/Model27.cpp"
    "${LAB1_MODEL_DIR}/Model39.cpp"
    InputSignal.cpp
    Simulation.cpp
    StabilityAnalyzer.cpp
)

target_include_directories(task02_ii02907_core PUBLIC
    "${LAB1_MODEL_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

add_executable(task_02_ii02907 main.cpp)
target_link_libraries(task_02_ii02907 PRIVATE task02_ii02907_core)
