@echo off
echo =======================================
echo  Compiling project and running tests...
echo =======================================

if not exist build mkdir build
cd build

cmake ../src -G "Visual Studio 17 2022" -A x64
cmake --build . --config Debug

echo =======================================
echo  Running Google Test...
echo =======================================
ctest --output-on-failure -C Debug

cd ..
pause