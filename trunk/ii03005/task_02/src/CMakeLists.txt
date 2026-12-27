cmake_minimum_required(VERSION 3.16)

set(TASK01_SRC "${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src")
add_executable(ii03005_task_02
    main.cpp
    StabilityAnalyzer.cpp
    "${TASK01_SRC}/Model1_8.cpp"
    "${TASK01_SRC}/Model2_3.cpp"
    "${TASK01_SRC}/Model3_3.cpp"
    "${TASK01_SRC}/InputSignal.cpp"
)
target_include_directories(ii03005_task_02 PRIVATE "${TASK01_SRC}")
target_compile_features(ii03005_task_02 PRIVATE cxx_std_17)
set_target_properties(ii03005_task_02 PROPERTIES CXX_EXTENSIONS OFF)
