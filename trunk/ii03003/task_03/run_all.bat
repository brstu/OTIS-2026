@echo off
setlocal
rem Edit the simulation settings below. Use a dot as the decimal separator.
rem Plant 1 uses a, b and delay. Plant 2 uses a, b and c. Plant 3 uses a and b.
set "OTIS_PID_plant=2"
set "OTIS_PID_mode=fixed"
set "OTIS_PID_target=1.0"
set "OTIS_PID_dt=0.1"
set "OTIS_PID_steps=200"
set "OTIS_PID_epsilon=0.01"
rem Leave gains empty to use the selected model's defaults.
set "OTIS_PID_kp="
set "OTIS_PID_ki="
set "OTIS_PID_kd="
set "OTIS_PID_y0=0.2"
set "OTIS_PID_y_previous=0.15"
set "OTIS_PID_u_previous=0.1"
pushd "%~dp0"
if errorlevel 1 exit /b 1
set "stage=configure"
echo [1/4] Configuring Lab 3
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release %*
if errorlevel 1 goto failed
set "stage=build and tests"
echo [2/4] Building and running Google Test
cmake --build build
if errorlevel 1 goto failed
ctest --test-dir build --output-on-failure
if errorlevel 1 goto failed
set "stage=simulation"
echo [3/4] Generating six transition plots and CSV files
for %%M in (1 2 3) do (
    for %%T in (0.6 1.0) do (
        build\src\otis_ii03003_task03.exe %%M fixed %%T 200 doc\plots\plant_%%M_target_%%T
        if errorlevel 1 goto failed
    )
)
set "stage=Doxygen"
echo [4/4] Generating Doxygen documentation
if exist build\doxygen\doxygen.exe (
    build\doxygen\doxygen.exe Doxyfile
) else (
    doxygen Doxyfile
)
if errorlevel 1 goto failed
:choose_model
echo.
set "stage=configured simulation"
build\src\otis_ii03003_task03.exe --batch-settings
set "simulation_status=%ERRORLEVEL%"
if "%simulation_status%"=="3" (
    popd
    exit /b 0
)
if not "%simulation_status%"=="0" if not "%simulation_status%"=="2" goto failed
set "stage=open PID plots"
for %%S in (pid target open_loop control) do (
    if not exist "%CD%\results\configured_%%S.svg" goto failed
    start "" "%CD%\results\configured_%%S.svg"
    if errorlevel 1 goto failed
)
echo [OK] Tests passed. Opened four plots for the configured scenario.
goto choose_model
:failed
echo [ERROR] Lab 3 failed during %stage%. 1>&2
popd
exit /b 1

