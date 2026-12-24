@echo off
cd /d "%~dp0"
cmake -S . -B build/tests -DBUILD_TESTING=ON || exit /b 1
cmake --build build/tests --config Release || exit /b 1
ctest --test-dir build/tests -C Release --output-on-failure --output-log "%CD%\build\tests\results.log" || exit /b 1
pause
