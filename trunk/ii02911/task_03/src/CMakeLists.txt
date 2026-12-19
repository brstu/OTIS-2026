
set(TASK01_MODELS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src")

add_library(pid_sim_lib STATIC
    plant_models.cpp
    pid_controller.cpp
    simulation.cpp

    ${TASK01_MODELS_DIR}/Model1_9.cpp
    ${TASK01_MODELS_DIR}/Model2_6.cpp
    ${TASK01_MODELS_DIR}/Model3_9.cpp
)

target_include_directories(pid_sim_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${TASK01_MODELS_DIR}
)

add_executable(pid_sim_app main.cpp)

target_link_libraries(pid_sim_app PRIVATE pid_sim_lib)

