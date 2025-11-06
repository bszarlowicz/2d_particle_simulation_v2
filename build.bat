@echo off
REM Build script for Windows

echo ==========================================
echo Particle Simulation 2D - Build Script
echo ==========================================
echo.

REM Create build directory
if not exist "build" (
    echo Creating build directory...
    mkdir build
)

cd build

REM Configure with CMake (adjust generator as needed)
echo Configuring with CMake...
cmake .. -G "Visual Studio 17 2022" -A x64

if %ERRORLEVEL% NEQ 0 (
    echo CMake configuration failed!
    pause
    exit /b 1
)

REM Build
echo.
echo Building project...
cmake --build . --config Release

if %ERRORLEVEL% NEQ 0 (
    echo Build failed!
    pause
    exit /b 1
)

echo.
echo ==========================================
echo Build completed successfully!
echo ==========================================
echo.
echo Executable: build\Release\ParticleSimulation.exe
echo.
echo Run with:
echo   build\Release\ParticleSimulation.exe serial     - Serial mode
echo   build\Release\ParticleSimulation.exe openmp     - OpenMP mode
echo   mpiexec -np 4 build\Release\ParticleSimulation.exe mpi  - MPI mode
echo   build\Release\ParticleSimulation.exe cuda       - CUDA mode
echo.
pause

