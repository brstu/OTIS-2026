cmake_minimum_required(VERSION 3.16)
project(task_02_ii02902 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(task_02_core_ii02902 STATIC
    DynamicSystem.h
    ControlSignal.h
    StabilityAnalyzer.h
    StabilityAnalyzer.cpp
    LinearModels.h
    LinearModels.cpp
    NonLinearModels.h
    NonLinearModels.cpp
    DiffEquations.h
    DiffEquations.cpp
    SimulationEngine.h
    SimulationEngine.cpp
)

target_include_directories(task_02_core_ii02902 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(task_02_ii02902 main.cpp)
target_link_libraries(task_02_ii02902 PRIVATE task_02_core_ii02902)

# Тесты и флаги покрытия подключаются ТОЛЬКО при локальной сборке (не на GitHub Actions)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    enable_testing()

    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(task_02_tests_ii02902
        ../test/test_models.cpp
    )

    target_link_libraries(task_02_tests_ii02902 PRIVATE
        task_02_core_ii02902
        GTest::gtest_main
        GTest::gmock
    )

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(task_02_core_ii02902 PRIVATE --coverage -O0 -g)
        target_link_options(task_02_core_ii02902 PUBLIC --coverage)
        target_compile_options(task_02_tests_ii02902 PRIVATE --coverage -O0 -g)
        target_link_options(task_02_tests_ii02902 PRIVATE --coverage)
    endif()

    add_test(NAME task_02_tests_ii02902 COMMAND task_02_tests_ii02902)
endif()