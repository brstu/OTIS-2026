cmake_minimum_required(VERSION 3.10)
project(Task03_PID)
set(CMAKE_CXX_STANDARD 17)

set(MODELS_DIR "../../task_01/src")

add_executable(pid_app
    main.cpp
    PIDController.cpp
    ${MODELS_DIR}/LinearModel.cpp
    ${MODELS_DIR}/NonLinearModel.cpp
    ${MODELS_DIR}/DiffEqModel.cpp
)
target_include_directories(pid_app PRIVATE ${MODELS_DIR} ${CMAKE_CURRENT_SOURCE_DIR})

include(FetchContent)
FetchContent_Declare(googletest GIT_REPOSITORY https://github.com/google/googletest.git GIT_TAG release-1.12.1)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(pid_tests
    ../test/test_pid.cpp
    PIDController.cpp
)
target_include_directories(pid_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(pid_tests gtest gtest_main)