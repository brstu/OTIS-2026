@echo off
setlocal
pushd "%~dp0"
if errorlevel 1 exit /b 1

set "stage=CMake configure"
echo [CONFIGURE] Lab 2, variant 12
cmake -S . -B build-tests -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=g++ -DBUILD_TESTING=ON -DOTIS_COVERAGE=ON
if errorlevel 1 goto failed
set "stage=CMake build"
echo [BUILD] Compiling application and tests
cmake --build build-tests
if errorlevel 1 goto failed

set "stage=Coverage cleanup"
for %%F in (build-tests\src\CMakeFiles\otis_ii03003_task02_models.dir\*.gcda) do (
    if exist "%%F" del /q "%%F"
    if exist "%%F" goto failed
)

rem Keep GCC runtime paths relative to the CTest working directory.
set "GCOV_PREFIX=src/CMakeFiles/otis_ii03003_task02_models.dir"
set "GCOV_PREFIX_STRIP=99"
set "stage=CTest"
echo [TEST] Running Google Test and the console check
ctest --test-dir build-tests --output-on-failure --output-junit "%CD%\build-tests\test-report.xml"
if errorlevel 1 goto failed

set "stage=gcov"
echo [COVERAGE] Measuring executable lines
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0coverage.ps1"
if errorlevel 1 goto failed
echo [OK] Tests passed and line coverage reached at least 75%%.
echo Reports: build-tests\test-report.xml build-tests\coverage.txt, build-tests\coverage.html
popd
exit /b 0

:failed
echo [ERROR] Failed during %stage%. See the diagnostic above. 1>&2
popd
exit /b 1

