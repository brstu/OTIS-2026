add_library(ii02904_task_03_core
    models.cpp
    pid_controller.cpp
    simulation.cpp
)
target_include_directories(ii02904_task_03_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

add_executable(ii02904_task_03 main.cpp)
target_link_libraries(ii02904_task_03 PRIVATE ii02904_task_03_core)
