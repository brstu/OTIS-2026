add_library(ii02924_task_04_simulation STATIC simulation.cpp)
target_include_directories(ii02924_task_04_simulation PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(ii02924_task_04_simulation PUBLIC cxx_std_17)
set_target_properties(ii02924_task_04_simulation PROPERTIES CXX_EXTENSIONS OFF)

add_executable(ii02924_task_04 main.cpp)
target_link_libraries(ii02924_task_04 PRIVATE ii02924_task_04_simulation)
set_target_properties(ii02924_task_04 PROPERTIES OUTPUT_NAME lab4 CXX_EXTENSIONS OFF)

if(MSVC)
    target_compile_options(ii02924_task_04_simulation PRIVATE /W4)
else()
    target_compile_options(ii02924_task_04_simulation PRIVATE -Wall -Wextra -Wpedantic)
endif()
