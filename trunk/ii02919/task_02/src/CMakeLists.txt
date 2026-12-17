cmake_minimum_required(VERSION 3.16)
project(ii02919_task_02_ci LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(ii02919_task_02_ci
    main.cpp
    MultiStepModel.cpp
    QuadraticFeedback.cpp
    HarmonicODE.cpp
    InputSignal.cpp
    ProcessFactory.cpp
    StabilityAnalyzer.cpp
)
