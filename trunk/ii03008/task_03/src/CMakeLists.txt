cmake_minimum_required(VERSION 3.16)
project(task_03_ii03008_src LANGUAGES CXX)

add_library(task_03_core
    models.cpp
    pid_controller.cpp
    simulation.cpp
)
target_include_directories(task_03_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(task_03_core PUBLIC cxx_std_17)

add_executable(task_03_ii03008 main.cpp)
target_link_libraries(task_03_ii03008 PRIVATE task_03_core)
