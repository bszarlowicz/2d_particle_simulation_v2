/**
 * Przykładowy plik konfiguracyjny dla zaawansowanych użytkowników
 * 
 * Aby użyć tego pliku:
 * 1. Skopiuj go jako src/config.h
 * 2. Include w Simulation.cpp: #include "config.h"
 * 3. Użyj stałych zamiast hardcoded wartości
 */

#ifndef CONFIG_H
#define CONFIG_H

// ============================================
// Parametry Symulacji
// ============================================

namespace Config {

// Wymiary okna
constexpr float WINDOW_WIDTH = 1200.0f;
constexpr float WINDOW_HEIGHT = 800.0f;

// Parametry cząstek
constexpr int NUM_PARTICLES = 500;
constexpr float PARTICLE_RADIUS = 5.0f;
constexpr float PARTICLE_MIN_VELOCITY = -100.0f;
constexpr float PARTICLE_MAX_VELOCITY = 100.0f;
constexpr float PARTICLE_MAX_SPEED = 300.0f;

// Fizyka
constexpr float RESTITUTION = 0.9f;  // Współczynnik odbicia (0.0 = całkowicie nieelastyczne, 1.0 = idealnie elastyczne)
constexpr float FRICTION = 0.99f;    // Tarcie (1.0 = brak, 0.0 = maksymalne)
constexpr float RANDOM_FORCE_MIN = -50.0f;
constexpr float RANDOM_FORCE_MAX = 50.0f;

// Optymalizacja kolizji
constexpr bool USE_GRID = true;
constexpr float GRID_CELL_SIZE_MULTIPLIER = 4.0f;  // Rozmiar komórki = radius * multiplier

// Wizualizacja
constexpr int TARGET_FPS = 60;
constexpr bool VSYNC = false;
constexpr bool SHOW_FPS = true;
constexpr bool SHOW_GRID = false;  // Nie zaimplementowane - do przyszłego rozwoju

// Kolory
namespace Colors {
    constexpr unsigned char BACKGROUND_R = 0;
    constexpr unsigned char BACKGROUND_G = 0;
    constexpr unsigned char BACKGROUND_B = 0;
    
    constexpr unsigned char DEFAULT_PARTICLE_R = 255;
    constexpr unsigned char DEFAULT_PARTICLE_G = 255;
    constexpr unsigned char DEFAULT_PARTICLE_B = 255;
}

// ============================================
// Parametry OpenMP
// ============================================

namespace OpenMP {
    constexpr int NUM_THREADS = 0;  // 0 = auto-detect, > 0 = manual
    constexpr bool DYNAMIC_SCHEDULING = false;
    constexpr int CHUNK_SIZE = 64;  // Dla schedule(dynamic, CHUNK_SIZE)
}

// ============================================
// Parametry MPI
// ============================================

namespace MPI {
    constexpr int GHOST_CELL_WIDTH = 20;  // Szerokość ghost cells na granicach
    constexpr bool VERBOSE = false;       // Wyświetlaj komunikaty debug
    constexpr int SYNC_INTERVAL = 10;     // Co ile kroków synchronizować (nie zaimplementowane)
}

// ============================================
// Parametry CUDA
// ============================================

namespace CUDA {
    constexpr int THREADS_PER_BLOCK = 256;
    constexpr int BLOCKS_PER_GRID = 0;  // 0 = auto-calculate
    constexpr bool UNIFIED_MEMORY = false;  // Użyj Unified Memory (wolniejsze ale prostsze)
    constexpr bool ASYNC_TRANSFER = false;  // Asynchroniczny transfer (nie zaimplementowane)
    
    // Dla zaawansowanych: wybór urządzenia GPU
    constexpr int DEVICE_ID = 0;  // Które GPU użyć (jeśli masz wiele)
}

// ============================================
// Debug i Profilowanie
// ============================================

namespace Debug {
    constexpr bool ENABLE_PROFILING = false;
    constexpr bool PRINT_PARTICLE_COUNT = false;
    constexpr bool PRINT_GRID_STATS = false;
    constexpr bool PRINT_COLLISION_COUNT = false;
    constexpr int STATS_INTERVAL = 60;  // Co ile klatek wyświetlać statystyki
}

// ============================================
// Predefiniowane Profile
// ============================================

// Wybierz jeden z profili, odkomentowując sekcję:

// PROFIL 1: Laptop/Słaby PC
/*
#undef NUM_PARTICLES
#undef TARGET_FPS
#define NUM_PARTICLES 200
#define TARGET_FPS 30
*/

// PROFIL 2: Desktop/Mocny PC
/*
#undef NUM_PARTICLES
#undef TARGET_FPS
#define NUM_PARTICLES 2000
#define TARGET_FPS 144
*/

// PROFIL 3: GPU Testing (wymaga CUDA)
/*
#undef NUM_PARTICLES
#undef TARGET_FPS
#undef CUDA::THREADS_PER_BLOCK
#define NUM_PARTICLES 10000
#define TARGET_FPS 60
namespace CUDA { constexpr int THREADS_PER_BLOCK = 512; }
*/

// PROFIL 4: MPI Cluster
/*
#undef NUM_PARTICLES
#define NUM_PARTICLES 5000
namespace MPI { constexpr bool VERBOSE = true; }
*/

// PROFIL 5: Debug/Development
/*
#undef NUM_PARTICLES
#undef TARGET_FPS
#define NUM_PARTICLES 50
#define TARGET_FPS 30
namespace Debug {
    constexpr bool ENABLE_PROFILING = true;
    constexpr bool PRINT_PARTICLE_COUNT = true;
    constexpr bool PRINT_GRID_STATS = true;
    constexpr bool PRINT_COLLISION_COUNT = true;
}
*/

} // namespace Config

// ============================================
// Makra Pomocnicze
// ============================================

// Konwersja stopni na radiany
#define DEG_TO_RAD(deg) ((deg) * 3.14159265358979323846 / 180.0)

// Losowa wartość float w przedziale [min, max]
#define RANDOM_FLOAT(min, max) ((min) + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX) / ((max) - (min))))

// Assert dla CUDA
#ifdef __CUDACC__
#define CUDA_ASSERT(call) \
    do { \
        cudaError_t err = call; \
        if (err != cudaSuccess) { \
            fprintf(stderr, "CUDA error at %s:%d: %s\n", __FILE__, __LINE__, cudaGetErrorString(err)); \
            exit(EXIT_FAILURE); \
        } \
    } while(0)
#endif

// Timer makro
#ifdef Config::Debug::ENABLE_PROFILING
#define START_TIMER() auto start_time = std::chrono::high_resolution_clock::now()
#define END_TIMER(name) \
    do { \
        auto end_time = std::chrono::high_resolution_clock::now(); \
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time); \
        std::cout << name << " took: " << duration.count() << " μs" << std::endl; \
    } while(0)
#else
#define START_TIMER()
#define END_TIMER(name)
#endif

#endif // CONFIG_H

