#!/bin/bash

# Benchmark script to compare different implementations

echo "=========================================="
echo "Particle Simulation 2D - Benchmarks"
echo "=========================================="
echo ""

EXECUTABLE="./build/ParticleSimulation"

if [ ! -f "$EXECUTABLE" ]; then
    echo "Error: Executable not found at $EXECUTABLE"
    echo "Please build the project first using ./build.sh"
    exit 1
fi

echo "Note: Each test runs for approximately 10 seconds"
echo "      Close the window or press Ctrl+C to stop"
echo ""

# Function to run benchmark
run_benchmark() {
    MODE=$1
    DESCRIPTION=$2
    
    echo "--------------------------------------"
    echo "Testing: $DESCRIPTION"
    echo "--------------------------------------"
    
    if [ "$MODE" == "mpi" ]; then
        echo "Command: mpirun -np 4 $EXECUTABLE $MODE"
        timeout 10 mpirun -np 4 $EXECUTABLE $MODE 2>/dev/null || true
    else
        echo "Command: $EXECUTABLE $MODE"
        timeout 10 $EXECUTABLE $MODE 2>/dev/null || true
    fi
    
    echo ""
    sleep 1
}

# Run benchmarks
run_benchmark "serial" "Serial (Single-threaded)"
run_benchmark "openmp" "OpenMP (Multi-threaded)"
run_benchmark "mpi" "MPI (Multi-process, 4 processes)"
run_benchmark "cuda" "CUDA (GPU)"

echo "=========================================="
echo "Benchmarks completed!"
echo "=========================================="
echo ""
echo "Compare the FPS values shown in window titles"
echo "to see performance differences between implementations."
echo ""

