cmake_minimum_required(VERSION 3.16)

add_executable(task3_ii03009
    main.cpp
    ../../task_01/src/Model1_8.cpp
    ../../task_01/src/Model2_10.cpp
    ../../task_01/src/Model3_2.cpp
)

target_include_directories(task3_ii03009 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src
)