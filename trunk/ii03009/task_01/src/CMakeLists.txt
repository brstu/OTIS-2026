add_executable(ii03009_task_01
    main.cpp
    InputSignal.cpp
    Model1_8.cpp
    Model2_10.cpp
    Model3_2.cpp
)

target_include_directories(ii03009_task_01 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(ii03009_task_01 PRIVATE cxx_std_17)