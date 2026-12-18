set(lab1_source "${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src")
# Use a short object-file name under MinGW, including when the project path is Unicode.
configure_file("${lab1_source}/models.cpp" "${CMAKE_CURRENT_BINARY_DIR}/lab1_models.cpp" COPYONLY)
add_library(otis_ii03003_pid_core STATIC pid.cpp "${CMAKE_CURRENT_BINARY_DIR}/lab1_models.cpp")
target_include_directories(otis_ii03003_pid_core PUBLIC "${lab1_source}/include" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(otis_ii03003_pid_core PUBLIC cxx_std_17)
add_executable(otis_ii03003_task03 main.cpp export.cpp)
target_link_libraries(otis_ii03003_task03 PRIVATE otis_ii03003_pid_core)

