cmake_minimum_required(VERSION 3.16)
project(OTIS_2026_Variant30_Task03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# По умолчанию тесты отключены: приложение можно собрать без доступа к GitHub.
option(BUILD_TESTING "Build GoogleTest unit tests" OFF)

set(TASK01_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../task_01/src")

if(NOT EXISTS "${TASK01_DIR}/Model1_9.cpp")
    message(FATAL_ERROR "Не найдены модели task_01/src. Папка task_01 должна находиться рядом с task_03.")
endif()

add_library(task03_core
    src/pid_controller.cpp
    src/simulation.cpp
    "${TASK01_DIR}/Model1_9.cpp"
    "${TASK01_DIR}/Model2_6.cpp"
    "${TASK01_DIR}/Model3_9.cpp"
    "${TASK01_DIR}/InputSignal.cpp"
)
target_include_directories(task03_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${TASK01_DIR}"
)

add_executable(task03_app src/main.cpp)
target_link_libraries(task03_app PRIVATE task03_core)
add_custom_command(TARGET task03_app POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/plot_results.py"
        "$<TARGET_FILE_DIR:task03_app>/plot_results.py"
)

if(BUILD_TESTING)
    include(CTest)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(task03_tests
        test/test_pid.cpp
        test/test_simulation.cpp
    )
    target_link_libraries(task03_tests PRIVATE task03_core GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(task03_tests)
endif()

if(MSVC)
    target_compile_options(task03_core PRIVATE /W4)
    target_compile_options(task03_app PRIVATE /W4)
else()
    target_compile_options(task03_core PRIVATE -Wall -Wextra -pedantic)
    target_compile_options(task03_app PRIVATE -Wall -Wextra -pedantic)
endif()
