add_library(models_ii03009
    diff_eq_3_9.cpp
    linear_model_1_9.cpp
    nonlinear_model_2_9.cpp
    stability_analyzer.cpp
)

target_include_directories(models_ii03009 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(task_02_app_ii03009 main.cpp)
target_link_libraries(task_02_app_ii03009 PRIVATE models_ii03009)

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../plot.py")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/../plot.py"
        "${CMAKE_CURRENT_BINARY_DIR}/plot.py"
        COPYONLY
    )
endif()
