
cmake_minimum_required(VERSION 3.15)

project(Task03Variant5)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

add_subdirectory(src)

add_executable(task_03
    src/main.cpp
)

target_link_libraries(task_03 PRIVATE pid_core)

if(BUILD_TESTING)
    add_subdirectory(test)
endif()
