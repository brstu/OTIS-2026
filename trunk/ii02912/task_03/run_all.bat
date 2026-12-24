
@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"

rem Configure MSYS2 UCRT64 and Python
set "PATH=C:\Users\User\AppData\Local\Python\pythoncore-3.15-64;C:\Users\User\AppData\Local\Python\pythoncore-3.15-64\Scripts;C:\msys64\ucrt64\bin;C:\msys64\usr\bin;%PATH%"

set "PYTHON=C:\Users\User\AppData\Local\Python\pythoncore-3.15-64\python.exe"
if not exist "%PYTHON%" set "PYTHON=python"
set "EXE=build_ninja\pid_sim.exe"

echo =======================================
echo [STEP 1/5] Compiling...
echo =======================================

if not exist build_ninja mkdir build_ninja

cmake -S . -B build_ninja -G Ninja -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 goto error

cmake --build build_ninja
if errorlevel 1 goto error

if not exist "%EXE%" goto error

echo =======================================
echo [STEP 2/5] Running unit tests...
echo =======================================

pushd build_ninja
ctest --output-on-failure
set "TESTS=%ERRORLEVEL%"
popd

if not "%TESTS%"=="0" goto error

echo =======================================
echo [STEP 3/5] Report tables and plots...
echo =======================================

rem Check Python and Matplotlib
"%PYTHON%" -c "import matplotlib; print('Matplotlib:', matplotlib.__version__)"
if errorlevel 1 goto error

if not exist results mkdir results
if not exist doc\images mkdir doc\images

rem Simulations for three models
for %%W in (20 40 60) do (
    "%EXE%" --model 1 --w %%W --kp 0.8 --ki 0.2 --kd 0.1 --n 100 --y0 0 --quiet --csv results\m1_w%%W.csv
    if errorlevel 1 goto error

    "%EXE%" --model 2 --w %%W --kp 1.0 --ki 0.4 --kd 0.1 --n 100 --y0 0 --quiet --csv results\m2_w%%W.csv
    if errorlevel 1 goto error

    "%EXE%" --model 3 --w %%W --kp 2.0 --ki 0.1 --kd 0.0 --n 100 --y0 0 --quiet --csv results\m3_w%%W.csv
    if errorlevel 1 goto error
)

rem Simulation mode B
"%EXE%" --model 1 --mode B --eps 0.05 --w 40 --kp 0.8 --ki 0.2 --kd 0.1 --csv results\m1_modeB.csv
if errorlevel 1 goto error

rem Comparison plots
for %%M in (1 2 3) do (
    "%PYTHON%" src\plot.py compare doc\images\model%%M_setpoints.png "Model %%M: w = 20, 40, 60" "results\m%%M_w20.csv=w=20" "results\m%%M_w40.csv=w=40" "results\m%%M_w60.csv=w=60"
    if errorlevel 1 goto error
)

rem Individual plots
for %%M in (1 2 3) do (
    "%PYTHON%" src\plot.py single results\m%%M_w40.csv doc\images\model%%M_w40.png
    if errorlevel 1 goto error
)

rem Verify generated images
for %%M in (1 2 3) do (
    if not exist doc\images\model%%M_setpoints.png goto error
    if not exist doc\images\model%%M_w40.png goto error
)

echo =======================================
echo [STEP 4/5] Generating Doxygen Docs...
echo =======================================

doxygen Doxyfile
if errorlevel 1 echo [WARNING] Doxygen failed, documentation was not updated.

echo =======================================
echo [STEP 5/5] Interactive run: enter parameters
echo =======================================

"%EXE%"
if errorlevel 1 goto error

echo =======================================
echo Execution Finished Successfully!
echo All tests passed and plots generated.
echo =======================================

pause
exit /b 0

:error
echo.
echo =======================================
echo [ERROR] Execution failed!
echo Check the error messages above.
echo =======================================
pause
exit /b 1
