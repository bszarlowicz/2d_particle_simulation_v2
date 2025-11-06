#!/bin/bash

# Build script for Linux/macOS

echo "=========================================="
echo "Particle Simulation 2D - Build Script"
echo "=========================================="
echo ""

# Create build directory
if [ ! -d "build" ]; then
    echo "Creating build directory..."
    mkdir build
fi

cd build

# Configure with CMake
echo "Configuring with CMake..."
cmake .. -DCMAKE_BUILD_TYPE=Release

if [ $? -ne 0 ]; then
    echo "CMake configuration failed!"
    exit 1
fi

# Build
echo ""
echo "Building project..."
make -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

if [ $? -ne 0 ]; then
    echo "Build failed!"
    exit 1
fi

echo ""
echo "=========================================="
echo "Build completed successfully!"
echo "=========================================="
echo ""
echo "Executable: build/ParticleSimulation"
echo ""
echo "Run with:"
echo "  ./build/ParticleSimulation serial     - Serial mode"
echo "  ./build/ParticleSimulation openmp     - OpenMP mode"
echo "  mpirun -np 4 ./build/ParticleSimulation mpi  - MPI mode (4 processes)"
echo "  ./build/ParticleSimulation cuda       - CUDA mode"
echo ""

