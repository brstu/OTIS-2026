@echo off
setlocal
cd /d "%~dp0" || exit /b 1
echo [1/4] Building the simulator and tests
cmake -S . -B build -DBUILD_TESTING=ON || exit /b 1
cmake --build build --config Debug || exit /b 1
echo [2/4] Running Google Test
ctest --test-dir build -C Debug --no-tests=error --output-on-failure || exit /b 1
echo [3/4] Generating documentation
doxygen Doxyfile || exit /b 1
echo [4/4] Starting simulator
for %%F in ("build\src\Debug\ii03012_task_03.exe" "build\src\ii03012_task_03.exe") do if exist %%F (
    %%F
    exit /b
)
exit /b 1
