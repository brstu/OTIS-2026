add_library(ii03023_task_03_lib STATIC
    plant_models.cpp
    regulator.cpp
    runner.cpp
)

target_include_directories(ii03023_task_03_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(ii03023_task_03_app main.cpp)
target_link_libraries(ii03023_task_03_app PRIVATE ii03023_task_03_lib)
