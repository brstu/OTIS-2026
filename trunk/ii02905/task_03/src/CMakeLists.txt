
add_library(pid_core
    PIDController.cpp
    Model15.cpp
    Model27.cpp
    Model39.cpp
    Simulation.cpp
    CSVWriter.cpp
)

target_include_directories(pid_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
