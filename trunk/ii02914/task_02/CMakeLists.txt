# Автономная сборка ЛР2 (используется скриптом run_tests.bat).
# Сборка в составе всего репозитория идёт через корневой CMakeLists.txt
# и подхватывает только src/CMakeLists.txt.
cmake_minimum_required(VERSION 3.14)
project(task_02 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_COVERAGE "Build with gcov instrumentation (GCC/Clang only)" OFF)

# Все исполняемые файлы кладём прямо в build/ (так проще из .bat)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# ------------------------------------------------------------------ Google Test
include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
# Windows: общая CRT с проектом (актуально для MSVC)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_subdirectory(src)   # ядро программы + приложение
add_subdirectory(test)  # модульные тесты
