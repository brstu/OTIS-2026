add_executable(task3_app 
    main.cpp 
    Plotter.cpp
    ../../task_02/src/StabilityAnalyzer.cpp
)

target_include_directories(task3_app PRIVATE     
    ${CMAKE_CURRENT_SOURCE_DIR}/../../task_02/src 
)