cmake_minimum_required(VERSION 3.15)
project(ii02927_task_02 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_COVERAGE "Enable coverage instrumentation" OFF)
if(ENABLE_COVERAGE)
    if(MSVC)
        add_compile_options(/Z7)
    else()
        add_compile_options(--coverage -O0 -g)
        add_link_options(--coverage)
    endif()
endif()

add_executable(ii02927_task_02
    main.cpp
    DynamicModel.h
    Model1_6.h
    Model2_8.h
    Model3_10.h
    SignalGenerator.h
    ModelCreator.h
    StabilityAnalyzer.h
)

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(test_models
    ../test/test_models.cpp
    DynamicModel.h
    Model1_6.h
    Model2_8.h
    Model3_10.h
    SignalGenerator.h
    ModelCreator.h
    StabilityAnalyzer.h
)

# ВАЖНО: чтобы test_models.cpp видел заголовки из src
target_include_directories(test_models PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(test_models
    PRIVATE
    GTest::gtest_main
    GTest::gmock
)

include(GoogleTest)
gtest_discover_tests(test_models)