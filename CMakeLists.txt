cmake_minimum_required(VERSION 3.18)
project(ParticleSimulation LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler flags
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native")

# Find SFML
find_package(SFML 2.5 COMPONENTS system window graphics REQUIRED)
if(NOT SFML_FOUND)
    message(FATAL_ERROR "SFML not found. Please install SFML.")
endif()

# Find OpenMP
find_package(OpenMP)
if(OpenMP_CXX_FOUND)
    message(STATUS "OpenMP found")
    set(HAVE_OPENMP TRUE)
else()
    message(WARNING "OpenMP not found. OpenMP features will be disabled.")
    set(HAVE_OPENMP FALSE)
endif()

# Find MPI (optional)
find_package(MPI)
if(MPI_CXX_FOUND)
    message(STATUS "MPI found")
    set(HAVE_MPI TRUE)
else()
    message(WARNING "MPI not found. MPI features will be disabled.")
    set(HAVE_MPI FALSE)
endif()

# Check for CUDA (optional)
include(CheckLanguage)
check_language(CUDA)
if(CMAKE_CUDA_COMPILER)
    enable_language(CUDA)
    find_package(CUDAToolkit)
    if(CUDAToolkit_FOUND)
        message(STATUS "CUDA found")
        set(HAVE_CUDA TRUE)
        set(CMAKE_CUDA_STANDARD 17)
        set(CMAKE_CUDA_STANDARD_REQUIRED ON)
        set(CMAKE_CUDA_ARCHITECTURES "60;70;75;80;86")
    else()
        set(HAVE_CUDA FALSE)
    endif()
else()
    message(WARNING "CUDA not found. CUDA features will be disabled.")
    set(HAVE_CUDA FALSE)
endif()

# Source files
set(SOURCES
    main.cpp
    src/Simulation.cpp
)

set(HEADERS
    src/Particle.h
    src/Simulation.h
)

# Create executable
if(HAVE_CUDA)
    set(CUDA_SOURCES src/cuda_kernels.cu)
    set(CUDA_HEADERS src/cuda_kernels.h)
    
    add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS} ${CUDA_SOURCES} ${CUDA_HEADERS})
    
    set_target_properties(${PROJECT_NAME} PROPERTIES
        CUDA_SEPARABLE_COMPILATION ON
        CUDA_RESOLVE_DEVICE_SYMBOLS ON
    )
    
    target_link_libraries(${PROJECT_NAME} PRIVATE CUDA::cudart CUDA::curand)
else()
    add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})
endif()

# Link SFML
target_link_libraries(${PROJECT_NAME} PRIVATE sfml-system sfml-window sfml-graphics)

# Link OpenMP
if(HAVE_OPENMP)
    target_link_libraries(${PROJECT_NAME} PRIVATE OpenMP::OpenMP_CXX)
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAVE_OPENMP)
endif()

# Link MPI
if(HAVE_MPI)
    target_link_libraries(${PROJECT_NAME} PRIVATE MPI::MPI_CXX)
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAVE_MPI)
endif()

# CUDA definitions
if(HAVE_CUDA)
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAVE_CUDA)
endif()

# Platform-specific settings
if(WIN32)
    # Windows-specific settings
    if(MSVC)
        target_compile_options(${PROJECT_NAME} PRIVATE /W4)
    endif()
elseif(UNIX)
    # Linux/Unix-specific settings
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
    target_link_libraries(${PROJECT_NAME} PRIVATE pthread)
endif()

# Install target
install(TARGETS ${PROJECT_NAME} DESTINATION bin)

# Print configuration summary
message(STATUS "")
message(STATUS "Configuration Summary:")
message(STATUS "  Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  SFML: Found")
message(STATUS "  OpenMP: ${HAVE_OPENMP}")
message(STATUS "  MPI: ${HAVE_MPI}")
message(STATUS "  CUDA: ${HAVE_CUDA}")
if(HAVE_CUDA)
    message(STATUS "  CUDA Architectures: ${CMAKE_CUDA_ARCHITECTURES}")
endif()
message(STATUS "")

