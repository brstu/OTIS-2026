set(previous_lab_src "${CMAKE_CURRENT_SOURCE_DIR}/../../task_02/src")
add_library(ii03010_task_03_core STATIC
    control.cpp
    plot.cpp
    "${previous_lab_src}/models.cpp"
)
target_compile_features(ii03010_task_03_core PUBLIC cxx_std_17)
target_include_directories(ii03010_task_03_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${previous_lab_src}")

add_executable(ii03010_task_03 main.cpp)
target_link_libraries(ii03010_task_03 PRIVATE ii03010_task_03_core)
if(WIN32)
    target_link_libraries(ii03010_task_03 PRIVATE shell32)
endif()
target_compile_definitions(ii03010_task_03 PRIVATE
    OTIS3_PLOT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../build/plots"
)
