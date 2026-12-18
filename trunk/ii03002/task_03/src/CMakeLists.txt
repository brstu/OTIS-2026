# The course build includes src/ directly, after task_02/src.
set(lab1 "${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src")
set(lab2 "${CMAKE_CURRENT_SOURCE_DIR}/../../task_02/src")

add_library(ii03002_control STATIC Control.cpp)
target_compile_features(ii03002_control PUBLIC cxx_std_17)
target_include_directories(ii03002_control PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${lab2}")
if(TARGET ii03002_task01_models)
    target_link_libraries(ii03002_control PUBLIC ii03002_task01_models)
else()
    target_sources(ii03002_control PRIVATE
        "${lab1}/Model1_9.cpp" "${lab1}/Model2_1.cpp" "${lab1}/Model3_3.cpp")
    target_include_directories(ii03002_control PUBLIC "${lab1}")
endif()

add_executable(ii03002_task_03 main.cpp)
target_link_libraries(ii03002_task_03 PRIVATE ii03002_control)
if(MSVC)
    target_compile_options(ii03002_control PUBLIC /utf-8)
endif()

# The common C++ build must also work on machines without Python.
find_package(Python3 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    file(TO_CMAKE_PATH "${Python3_EXECUTABLE}" python_path)
    target_compile_definitions(ii03002_task_03 PRIVATE
        PID_PYTHON="${python_path}"
        PID_PLOT="${CMAKE_CURRENT_SOURCE_DIR}/plot.py")
endif()
