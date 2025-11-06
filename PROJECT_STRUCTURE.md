# Struktura Projektu - Szczegółowy Opis

## Drzewo Katalogów

```
projekt_simple/
│
├── 📄 CMakeLists.txt           # Konfiguracja CMake - wykrywa zależności, konfiguruje kompilację
├── 📄 main.cpp                 # Punkt wejścia - pętla główna, SFML, obsługa zdarzeń
│
├── 📁 src/                     # Kod źródłowy projektu
│   ├── 📄 Particle.h           # Definicja klasy Particle
│   ├── 📄 Simulation.h         # Deklaracja klasy Simulation
│   ├── 📄 Simulation.cpp       # Implementacja logiki (Serial, OpenMP, MPI)
│   ├── 📄 cuda_kernels.h       # Deklaracje funkcji i kerneli CUDA
│   └── 📄 cuda_kernels.cu      # Implementacja kerneli GPU
│
├── 📁 build/                   # (Tworzony podczas kompilacji) Pliki binarne
│   ├── CMakeCache.txt
│   ├── Makefile / *.sln
│   └── ParticleSimulation      # Wykonywalny program
│
├── 📄 README.md                # Główna dokumentacja projektu
├── 📄 INSTALL.md               # Szczegółowe instrukcje instalacji zależności
├── 📄 QUICKSTART.md            # Szybki start dla nowych użytkowników
├── 📄 TECHNICAL.md             # Szczegóły techniczne implementacji
├── 📄 PROJECT_STRUCTURE.md     # Ten plik
│
├── 📄 .gitignore               # Pliki ignorowane przez Git
├── 📄 .cursorrules             # Reguły projektu dla AI assistant
│
├── 📄 build.sh                 # Skrypt kompilacji dla Linux/macOS
├── 📄 build.bat                # Skrypt kompilacji dla Windows
├── 📄 run_benchmarks.sh        # Skrypt do testowania wydajności
│
└── 📄 config_example.h         # Przykładowa konfiguracja (nieaktywna)
```

---

## Szczegółowy Opis Plików

### 🔧 Pliki Konfiguracji i Budowania

#### `CMakeLists.txt`
**Rozmiar**: ~150 linii  
**Funkcja**: Konfiguruje proces kompilacji
- Wykrywa dostępne biblioteki (SFML, OpenMP, MPI, CUDA)
- Ustawia flagi kompilacji (-O3, -march=native)
- Konfiguruje linker
- Definiuje makra preprocesora (HAVE_OPENMP, HAVE_MPI, HAVE_CUDA)

**Kluczowe sekcje**:
```cmake
find_package(SFML ...)      # Szuka SFML
find_package(OpenMP ...)    # Szuka OpenMP
check_language(CUDA)        # Sprawdza CUDA
```

#### `build.sh` / `build.bat`
**Funkcja**: Upraszczają proces kompilacji
- Tworzą katalog `build/`
- Uruchamiają CMake
- Kompilują projekt
- Wyświetlają instrukcje uruchomienia

---

### 💻 Kod Źródłowy

#### `main.cpp`
**Rozmiar**: ~160 linii  
**Odpowiedzialność**: Główna pętla aplikacji

**Kluczowe elementy**:
```cpp
int main(int argc, char* argv[]) {
    // 1. Inicjalizacja MPI (jeśli dostępne)
    MPI_Init(&argc, &argv);
    
    // 2. Parsowanie argumentów (serial/openmp/mpi/cuda)
    SimulationMode mode = parse_arguments(argc, argv);
    
    // 3. Utworzenie okna SFML
    sf::RenderWindow window(...);
    
    // 4. Utworzenie symulacji
    Simulation simulation(...);
    
    // 5. Główna pętla
    while (window.isOpen()) {
        // Obsługa zdarzeń (zamknięcie, klawisze)
        // Update symulacji
        // Renderowanie
        // Pomiar FPS
    }
    
    // 6. Finalizacja MPI
    MPI_Finalize();
}
```

**Zależności**:
- SFML: Graphics, Window, System
- (Opcjonalnie) MPI

---

#### `src/Particle.h`
**Rozmiar**: ~50 linii  
**Typ**: Header-only class

**Struktura klasy**:
```cpp
class Particle {
public:
    // Dane fizyczne
    sf::Vector2f position;
    sf::Vector2f velocity;
    float radius;
    
    // Wizualizacja
    sf::Color color;
    sf::CircleShape shape;
    
    // Statystyki
    int collision_counter;
    
    // Metody
    void update(float dt);          // Aktualizacja pozycji
    void draw(RenderWindow& window); // Renderowanie
    void changeColor();             // Losowa zmiana koloru
    void incrementCollisionCounter();
};
```

**Odpowiedzialność**: Reprezentacja pojedynczej cząstki

---

#### `src/Simulation.h`
**Rozmiar**: ~60 linii  
**Typ**: Deklaracje klasy

**Kluczowe elementy**:
```cpp
enum class SimulationMode {
    SERIAL, OPENMP, MPI, CUDA
};

class Simulation {
public:
    Simulation(float width, float height, int num_particles, float radius);
    void update(float dt, SimulationMode mode);
    void draw(sf::RenderWindow& window);

private:
    // Implementacje
    void update_serial(float dt);
    void update_openmp(float dt);
    void update_mpi(float dt);
    void update_cuda(float dt);
    
    // Fizyka
    void check_wall_collisions(Particle& p);
    void check_particle_collisions_naive();
    void check_particle_collisions_grid();
    void handle_collision(Particle& p1, Particle& p2);
    void add_random_movement(Particle& p, float dt);
    
    // Siatka
    void build_grid();
    void clear_grid();
    
    // Dane
    std::vector<Particle> particles;
    std::vector<std::vector<GridCell>> grid;
    sf::Vector2f bounds;
};
```

---

#### `src/Simulation.cpp`
**Rozmiar**: ~400 linii  
**Typ**: Implementacja

**Podział na sekcje**:

1. **Konstruktor** (linijki ~15-35)
   - Inicjalizacja RNG
   - Tworzenie cząstek w losowych pozycjach
   - Konfiguracja siatki

2. **update()** (linijki ~37-48)
   - Dispatcher do właściwej implementacji

3. **update_serial()** (linijki ~50-70)
   - Bazowa implementacja jednowątkowa
   - Punkt odniesienia dla porównań

4. **update_openmp()** (linijki ~72-140)
   - `#pragma omp parallel for` dla pętli
   - Równoległe przetwarzanie komórek siatki

5. **update_mpi()** (linijki ~142-310)
   - Dekompozycja domeny
   - MPI_Send/MPI_Recv dla granic
   - Wymiana cząstek między procesami

6. **update_cuda()** (linijki ~312-370)
   - Konwersja do ParticleData
   - cudaMalloc/cudaMemcpy
   - Wywołanie kerneli
   - Transfer wyników z GPU

7. **Fizyka i kolizje** (linijki ~372-500)
   - check_wall_collisions(): Odbicia od krawędzi
   - check_particle_collisions_naive(): O(N²)
   - check_particle_collisions_grid(): O(N)
   - handle_collision(): Elastyczne zderzenia

8. **Zarządzanie siatką** (linijki ~502-580)
   - build_grid(): Przypisanie cząstek do komórek
   - clear_grid(): Czyszczenie przed następną klatką
   - get_grid_coords(): Obliczenie pozycji w siatce

**Zależności**:
- Particle.h
- SFML
- OpenMP (opcjonalnie)
- MPI (opcjonalnie)
- CUDA (opcjonalnie)

---

#### `src/cuda_kernels.h`
**Rozmiar**: ~60 linii  
**Typ**: Deklaracje i interfejs C

**Kluczowe elementy**:
```cpp
// Struktura danych GPU-compatible
struct ParticleData {
    float pos_x, pos_y;
    float vel_x, vel_y;
    float radius;
    int collision_counter;
};

// Funkcje wywoływane z CPU (extern "C")
void cuda_update_positions(ParticleData* particles, int N, float dt);
void cuda_add_random_movement(ParticleData* particles, int N, float dt, uint seed);
void cuda_check_wall_collisions(ParticleData* particles, int N, float w, float h);
```

**Warunkowa kompilacja**:
- Z CUDA: Prawdziwe deklaracje
- Bez CUDA: Puste stub'y

---

#### `src/cuda_kernels.cu`
**Rozmiar**: ~350 linii  
**Typ**: Implementacja GPU

**Struktura**:

1. **Kernele CUDA** (oznaczone `__global__`)
   ```cuda
   __global__ void kernel_update_positions(...)
   __global__ void kernel_add_random_movement(...)
   __global__ void kernel_check_wall_collisions(...)
   __global__ void kernel_check_particle_collisions_grid(...)
   ```

2. **Host functions** (extern "C")
   ```cpp
   void cuda_update_positions(...) {
       int threads = 256;
       int blocks = (N + threads - 1) / threads;
       kernel_update_positions<<<blocks, threads>>>(params);
       cudaDeviceSynchronize();
   }
   ```

**Techniki użyte**:
- cuRAND dla generowania losowych liczb
- Shared memory (w przyszłych optymalizacjach)
- Grid-stride loops
- Coalesced memory access

---

### 📚 Dokumentacja

#### `README.md`
**Rozmiar**: ~400 linii  
**Zawartość**:
- Opis projektu
- Wymagania i instalacja
- Instrukcje kompilacji
- Użycie i sterowanie
- Analiza wydajności
- Troubleshooting

#### `INSTALL.md`
**Rozmiar**: ~500 linii  
**Zawartość**:
- Szczegółowe instrukcje dla Windows/Linux/macOS
- Instalacja SFML, OpenMP, MPI, CUDA
- Weryfikacja instalacji
- Rozwiązywanie problemów

#### `QUICKSTART.md`
**Rozmiar**: ~250 linii  
**Zawartość**:
- 5-minutowy przewodnik
- Szybkie FAQ
- Pierwsze eksperymenty
- Gotowe szablony

#### `TECHNICAL.md`
**Rozmiar**: ~600 linii  
**Zawartość**:
- Architektura projektu
- Szczegóły implementacji
- Optymalizacje
- Analiza wydajności
- Literatura

---

## Przepływ Danych

### Serial Mode
```
main() → Simulation::update(SERIAL) → update_serial()
  ↓
  ├─ add_random_movement() dla każdej cząstki
  ├─ particle.update(dt) dla każdej cząstki
  ├─ check_wall_collisions() dla każdej cząstki
  └─ build_grid() → check_particle_collisions_grid()
       ↓
       └─ handle_collision() dla par w siatce
```

### OpenMP Mode
```
main() → Simulation::update(OPENMP) → update_openmp()
  ↓
  ├─ #pragma omp parallel for: add_random_movement()
  ├─ #pragma omp parallel for: particle.update(dt)
  ├─ #pragma omp parallel for: check_wall_collisions()
  └─ build_grid() + #pragma omp parallel for collapse(2): check_collisions_grid()
```

### MPI Mode
```
main() (każdy proces)
  ↓
MPI_Init()
  ↓
Simulation::update(MPI) → update_mpi()
  ↓
  ├─ Aktualizuj lokalne cząstki
  ├─ Identyfikuj cząstki do wysłania
  ├─ MPI_Send() do sąsiadów
  ├─ MPI_Recv() od sąsiadów
  └─ check_particle_collisions_grid() lokalnie
  ↓
MPI_Finalize()
```

### CUDA Mode
```
main() → Simulation::update(CUDA) → update_cuda()
  ↓
  ├─ Konwersja Particle → ParticleData (CPU)
  ├─ cudaMalloc() - alokacja na GPU
  ├─ cudaMemcpy() - transfer CPU → GPU
  ├─ cuda_add_random_movement<<<>>>()
  ├─ cuda_update_positions<<<>>>()
  ├─ cuda_check_wall_collisions<<<>>>()
  ├─ cudaDeviceSynchronize()
  ├─ cudaMemcpy() - transfer GPU → CPU
  ├─ cudaFree()
  └─ check_particle_collisions_grid() (CPU)
```

---

## Zależności między Plikami

```
main.cpp
  ├─ include: Simulation.h, SFML, MPI (opcja)
  └─ link: Simulation.o, SFML, MPI (opcja)

Simulation.h
  ├─ include: Particle.h, SFML
  
Simulation.cpp
  ├─ include: Simulation.h, OpenMP, MPI, cuda_kernels.h
  └─ link: OpenMP, MPI, CUDA (opcje)

cuda_kernels.cu
  ├─ include: cuda_kernels.h, CUDA runtime, cuRAND
  └─ compile: nvcc

CMakeLists.txt
  ├─ find: SFML, OpenMP, MPI, CUDA
  ├─ compile: *.cpp, *.cu
  └─ link: executable + libs
```

---

## Punkty Rozszerzenia

### Łatwe modyfikacje:
1. **Zmiana parametrów**: main.cpp (NUM_PARTICLES, WINDOW_SIZE)
2. **Fizyka**: Simulation.cpp (handle_collision, add_random_movement)
3. **Kolory**: Particle.h (changeColor)

### Średnie modyfikacje:
1. **Nowa implementacja równoległa**: Dodaj `update_xxx()` w Simulation.cpp
2. **Optymalizacje siatki**: Zmień `build_grid()` i `check_particle_collisions_grid()`
3. **Więcej kerneli CUDA**: Dodaj w cuda_kernels.cu

### Zaawansowane modyfikacje:
1. **Pełne GPU collision detection**: Zaimplementuj sorting i spatial hashing na GPU
2. **Zaawansowane MPI**: Asynchroniczna komunikacja, load balancing
3. **Nowa fizyka**: Grawitacja, ładunki elektryczne, molekuły

---

## Metryki Kodu

| Plik | Linie | Funkcje | Klasy | Kompleksność |
|------|-------|---------|-------|--------------|
| main.cpp | 160 | 1 | 0 | Niska |
| Particle.h | 50 | 5 | 1 | Bardzo niska |
| Simulation.h | 60 | 15 | 1 | Niska |
| Simulation.cpp | 400 | 15 | 1 | Średnia-Wysoka |
| cuda_kernels.h | 60 | 5 | 0 | Niska |
| cuda_kernels.cu | 350 | 9 | 0 | Średnia |
| **RAZEM** | **~1080** | **50** | **2** | - |

---

## Podsumowanie

Ten projekt jest dobrze zorganizowany dla celów edukacyjnych:

✅ **Czytelna struktura**: Logiczne oddzielenie plików  
✅ **Modularność**: Łatwe dodawanie nowych implementacji  
✅ **Dokumentacja**: Pełna dokumentacja dla wszystkich poziomów  
✅ **Skalowalność**: Od 100 do 10000+ cząstek  
✅ **Przenośność**: Windows, Linux, macOS  
✅ **Kompletność**: Wszystkie tryby równoległości (Serial, OpenMP, MPI, CUDA)

Projekt idealnie demonstruje różnice między technikami programowania równoległego i może służyć jako:
- 📖 Materiał edukacyjny
- 🔬 Benchmark programowania równoległego
- 🏗️ Szablon dla podobnych projektów
- 🎮 Interaktywna demonstracja fizyki

