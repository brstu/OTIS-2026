set(plant "${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src")
add_library(ii03012_pid STATIC control.cpp "${plant}/Model.cpp" "${plant}/LinearModels.cpp"
    "${plant}/NonLinearModels.cpp" "${plant}/DiffEquations.cpp")
target_include_directories(ii03012_pid PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${plant}")
target_compile_features(ii03012_pid PUBLIC cxx_std_17)
add_executable(ii03012_task_03 main.cpp)
target_link_libraries(ii03012_task_03 PRIVATE ii03012_pid)
