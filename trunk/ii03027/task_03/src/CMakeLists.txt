add_library(task03_src_lib STATIC
    pid.cpp
    plant.cpp
)

target_include_directories(task03_src_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})