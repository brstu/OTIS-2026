@echo off
setlocal
set "OTIS3_LAB=%~dp0."
set "OTIS3_BUILD=%~dp0build"
pushd "%OTIS3_LAB%"
if errorlevel 1 exit /b 1

if not exist "%OTIS3_BUILD%\tmp" mkdir "%OTIS3_BUILD%\tmp"
if errorlevel 1 goto failed
set "TEMP=%OTIS3_BUILD%\tmp"
set "TMP=%OTIS3_BUILD%\tmp"

echo [1/3] Configuring and building with CMake...
cmake -S "%OTIS3_LAB%" -B "%OTIS3_BUILD%" -DBUILD_TESTING=ON
if errorlevel 1 goto failed
cmake --build "%OTIS3_BUILD%" --config Debug
if errorlevel 1 goto failed

echo [2/3] Running Google Test...
ctest --test-dir "%OTIS3_BUILD%" -C Debug --output-on-failure --no-tests=error --output-junit "%OTIS3_BUILD%\test-results.xml"
if errorlevel 1 goto failed

echo [3/3] Generating Doxygen HTML...
if defined DOXYGEN_EXE (
    set "OTIS3_DOXYGEN=%DOXYGEN_EXE%"
) else if exist "%OTIS3_BUILD%\tools\doxygen\doxygen.exe" (
    set "OTIS3_DOXYGEN=%OTIS3_BUILD%\tools\doxygen\doxygen.exe"
) else (
    set "OTIS3_DOXYGEN=doxygen"
)
"%OTIS3_DOXYGEN%" --version
if errorlevel 1 (
    echo Doxygen is required. Use PATH or set DOXYGEN_EXE to its full path. 1>&2
    goto failed
)
"%OTIS3_DOXYGEN%" Doxyfile
if errorlevel 1 goto failed
if not exist "doc\html\index.html" goto failed

echo Completed. Open doc\html\index.html.
popd
exit /b 0

:failed
echo A build, test or documentation step failed. 1>&2
popd
exit /b 1
