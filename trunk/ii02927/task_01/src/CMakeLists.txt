cmake_minimum_required(VERSION 3.15)
project(ii02927_task_01 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---- Флаги покрытия кода (для SonarCloud) ----
option(ENABLE_COVERAGE "Enable coverage instrumentation" OFF)

if(ENABLE_COVERAGE)
    if(MSVC)
        # Visual Studio / MSVC
        add_compile_options(/Z7)
        add_compile_options(/fsanitize-coverage=inline-8bit-counters)
    else()
        # GCC / Clang (Linux CI, MinGW)
        add_compile_options(--coverage -O0 -g)
        add_link_options(--coverage)
    endif()
endif()

# ---- Основная программа ----
add_executable(ii02927_task_01
    main.cpp
    DynamicModel.h
    Model1_6.h
    Model2_8.h
    Model3_10.h
    SignalGenerator.h
    ModelCreator.h
)