cmake_minimum_required(VERSION 3.18)
project(ii03002_task_03 LANGUAGES CXX)

include(CTest)
add_subdirectory(src)
if(BUILD_TESTING)
    add_subdirectory(test)
endif()
