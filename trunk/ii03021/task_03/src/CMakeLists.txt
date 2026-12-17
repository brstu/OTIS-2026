cmake_minimum_required(VERSION 3.14)
project(ii03021_task_03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(ii03021_task_03_pidlib
  plant.cpp
  pid.cpp
  simulation.cpp
  cli.cpp
  plot.cpp
  interactive.cpp
  path_utils.cpp
)
target_include_directories(ii03021_task_03_pidlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
if(WIN32)
  target_link_libraries(ii03021_task_03_pidlib PRIVATE shell32)
endif()

add_executable(ii03021_task_03 main.cpp)
set_target_properties(ii03021_task_03 PROPERTIES OUTPUT_NAME pid_sim)
target_link_libraries(ii03021_task_03 PRIVATE ii03021_task_03_pidlib)

# ---- Google Test ----
include(FetchContent)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(ii03021_task_03_tests ../test/test_main.cpp)
set_target_properties(ii03021_task_03_tests PROPERTIES OUTPUT_NAME pid_tests)
target_link_libraries(ii03021_task_03_tests PRIVATE ii03021_task_03_pidlib GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(ii03021_task_03_tests)
