cmake_minimum_required(VERSION 3.18)
project(ParticleSimulation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# SFML
set(SFML_REQUESTED_VERSION 3.0)
find_package(SFML ${SFML_REQUESTED_VERSION} QUIET COMPONENTS Graphics Window System)
if(NOT SFML_FOUND)
    message(STATUS "SFML 3.x not found, trying SFML 2.x compatibility mode")
    find_package(SFML 2.5 REQUIRED COMPONENTS graphics window system)
    add_library(SFML::Graphics INTERFACE IMPORTED)
    target_link_libraries(SFML::Graphics INTERFACE sfml-graphics)
    add_library(SFML::Window INTERFACE IMPORTED)
    target_link_libraries(SFML::Window INTERFACE sfml-window)
    add_library(SFML::System INTERFACE IMPORTED)
    target_link_libraries(SFML::System INTERFACE sfml-system)
    set(SFML_COMPAT_MODE "2.x (aliased to 3.x-style targets)")
else()
    set(SFML_COMPAT_MODE "3.x native")
endif()

find_package(OpenMP)
if(OpenMP_CXX_FOUND)
    message(STATUS "OpenMP found")
    set(HAVE_OPENMP TRUE)
else()
    message(WARNING "OpenMP not found. OpenMP features will be disabled.")
    set(HAVE_OPENMP FALSE)
endif()

find_package(MPI)
if(MPI_CXX_FOUND)
    message(STATUS "MPI found")
    set(HAVE_MPI TRUE)
else()
    message(WARNING "MPI not found. MPI features will be disabled.")
    set(HAVE_MPI FALSE)
endif()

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
        set(CMAKE_CUDA_ARCHITECTURES "75;80;86")
    else()
        set(HAVE_CUDA FALSE)
    endif()
else()
    message(WARNING "CUDA not found. CUDA features will be disabled.")
    set(HAVE_CUDA FALSE)
endif()

set(SOURCES
    main.cpp
    src/Simulation.cpp
)
set(HEADERS
    src/Particle.h
    src/Simulation.h
)

if(HAVE_CUDA)
    set(CUDA_SOURCES src/cuda_kernels.cu)
    set(CUDA_HEADERS src/cuda_kernels.h)
    add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS} ${CUDA_SOURCES} ${CUDA_HEADERS})
    set_target_properties(${PROJECT_NAME} PROPERTIES CUDA_SEPARABLE_COMPILATION ON)
    target_link_libraries(${PROJECT_NAME} PRIVATE CUDA::cudart CUDA::curand)
else()
    add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})
endif()

# -----------------------------------------------------------------------------
# TO JEST POPRAWIONY BLOK
# Używamy wyrażeń generatora, aby flagi trafiły TYLKO do C++
# -----------------------------------------------------------------------------
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:/O2>
        $<$<COMPILE_LANGUAGE:CXX>:/permissive->
        $<$<COMPILE_LANGUAGE:CXX>:/W4>
    )
else()
    target_compile_options(${PROJECT_NAME} PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-O3>
        $<$<COMPILE_LANGUAGE:CXX>:-march=native>
        $<$<COMPILE_LANGUAGE:CXX>:-Wall>
        $<$<COMPILE_LANGUAGE:CXX>:-Wextra>
    )
endif()
# -----------------------------------------------------------------------------

# (Opcjonalnie) dedykowane flagi dla CUDA źródeł
if(HAVE_CUDA)
    # Ta flaga jest bezpieczna, bo dotyczy tylko plików .cu
    set_source_files_properties(src/cuda_kernels.cu PROPERTIES COMPILE_FLAGS "--use_fast_math")
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE SFML::Graphics SFML::Window SFML::System)

if(HAVE_OPENMP)
    target_link_libraries(${PROJECT_NAME} PRIVATE OpenMP::OpenMP_CXX)
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAVE_OPENMP)
endif()

if(HAVE_MPI)
    target_link_libraries(${PROJECT_NAME} PRIVATE MPI::MPI_CXX)
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAVE_MPI)
endif()

if(HAVE_CUDA)
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAVE_CUDA)
endif()

if(UNIX)
    target_link_libraries(${PROJECT_NAME} PRIVATE pthread)
endif()

install(TARGETS ${PROJECT_NAME} DESTINATION bin)

message(STATUS "")
message(STATUS "Configuration Summary:")
message(STATUS "  Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  SFML mode: ${SFML_COMPAT_MODE}")
message(STATUS "  OpenMP: ${HAVE_OPENMP}")
message(STATUS "  MPI: ${HAVE_MPI}")
message(STATUS "  CUDA: ${HAVE_CUDA}")
if(HAVE_CUDA)
    message(STATUS "  CUDA Architectures: ${CMAKE_CUDA_ARCHITECTURES}")
endif()
message(STATUS "")