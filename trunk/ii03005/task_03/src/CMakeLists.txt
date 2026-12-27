# The course CMake project includes this directory directly.
set(plant_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src")
set(analysis_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../task_02/src")

add_library(ii03005_feedback STATIC
    Feedback.cpp Chart.cpp
    "${plant_dir}/Model1_8.cpp"
    "${plant_dir}/Model2_3.cpp"
    "${plant_dir}/Model3_3.cpp"
    "${analysis_dir}/StabilityAnalyzer.cpp")
target_include_directories(ii03005_feedback PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}" "${plant_dir}" "${analysis_dir}")
target_compile_features(ii03005_feedback PUBLIC cxx_std_17)
if(MSVC)
    target_compile_options(ii03005_feedback PUBLIC /utf-8)
endif()

add_executable(ii03005_task_03 main.cpp)
target_link_libraries(ii03005_task_03 PRIVATE ii03005_feedback)
if(WIN32)
    target_link_libraries(ii03005_task_03 PRIVATE shell32)
endif()
