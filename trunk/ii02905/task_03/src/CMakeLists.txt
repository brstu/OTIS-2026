
add_library(pid_core
    PIDController.cpp
    Simulation.cpp
    CSVWriter.cpp

    ../../task01/src/Model15.cpp
    ../../task01/src/Model27.cpp
    ../../task01/src/Model39.cpp
)

target_include_directories(pid_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../task01/src
)
