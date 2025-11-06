# Particle Simulation 2D - Parallel Computing Project

Symulacja cząstek 2D z implementacją różnych technik programowania równoległego (OpenMP, MPI, CUDA).

## Opis Projektu

Projekt implementuje symulację wielu cząstek poruszających się losowo na planszy 2D. Cząstki odbijają się od krawędzi i od siebie nawzajem, zmieniając kolor przy kolizjach. Projekt demonstruje różne podejścia do programowania równoległego:

- **Serial** - Podstawowa implementacja jednowątkowa
- **OpenMP** - Równoległość na współdzielonej pamięci (wielowątkowość)
- **MPI** - Równoległość na rozproszonej pamięci (wiele procesów)
- **CUDA** - Akceleracja na GPU (obliczenia masowo równoległe)

## Funkcje

- Wizualizacja w czasie rzeczywistym (SFML)
- Pomiar FPS
- Optymalizacja detekcji kolizji przez spatial partitioning (siatka)
- Przełączanie między trybami podczas działania (klawisze 1-4)
- Fizyka kolizji elastycznych
- Losowy ruch cząstek

## Wymagania

### Podstawowe (wymagane):
- C++17 lub nowszy
- CMake 3.18+
- SFML 2.5+

### Opcjonalne (dla pełnej funkcjonalności):
- OpenMP (zazwyczaj w GCC/Clang)
- MPI (OpenMPI, MPICH)
- CUDA Toolkit 11.0+ (dla GPU NVIDIA)

## Instalacja Zależności

### Windows

#### SFML:
```bash
# Użyj vcpkg
vcpkg install sfml:x64-windows

# Lub pobierz ze strony: https://www.sfml-dev.org/download.php
```

#### OpenMP:
- Visual Studio: Wbudowane (włącz w Project Properties → C/C++ → Language → OpenMP Support)
- MinGW: Zazwyczaj dostępne

#### MPI:
```bash
# Microsoft MPI
# Pobierz z: https://docs.microsoft.com/en-us/message-passing-interface/microsoft-mpi
```

#### CUDA:
```bash
# Pobierz CUDA Toolkit z: https://developer.nvidia.com/cuda-downloads
```

### Linux (Ubuntu/Debian)

```bash
# SFML
sudo apt-get update
sudo apt-get install libsfml-dev

# OpenMP (zazwyczaj w GCC)
sudo apt-get install libomp-dev

# MPI
sudo apt-get install libopenmpi-dev openmpi-bin

# CUDA (jeśli masz kartę NVIDIA)
# Postępuj zgodnie z instrukcjami: https://developer.nvidia.com/cuda-downloads
```

### Linux (Fedora/RHEL)

```bash
# SFML
sudo dnf install SFML-devel

# OpenMP
sudo dnf install libomp-devel

# MPI
sudo dnf install openmpi-devel

# CUDA
# Postępuj zgodnie z instrukcjami NVIDIA
```

### macOS

```bash
# Użyj Homebrew
brew install sfml
brew install open-mpi

# OpenMP dla Clang
brew install libomp

# CUDA nie jest dostępne na macOS (od macOS 10.14+)
```

## Kompilacja

### Linux/macOS

```bash
# Utwórz katalog budowania
mkdir build
cd build

# Konfiguracja CMake
cmake ..

# Kompilacja
make -j$(nproc)

# Uruchomienie
./ParticleSimulation [mode]
```

### Windows (Visual Studio)

```bash
# Utwórz katalog budowania
mkdir build
cd build

# Konfiguracja CMake dla Visual Studio 2019/2022
cmake .. -G "Visual Studio 16 2019" -A x64
# lub
cmake .. -G "Visual Studio 17 2022" -A x64

# Kompilacja
cmake --build . --config Release

# Uruchomienie
Release\ParticleSimulation.exe [mode]
```

### Windows (MinGW)

```bash
mkdir build
cd build
cmake .. -G "MinGW Makefiles"
mingw32-make -j4
ParticleSimulation.exe [mode]
```

## Uruchamianie

### Tryby symulacji:

```bash
# Serial (jednowątkowy)
./ParticleSimulation serial

# OpenMP (wielowątkowy)
./ParticleSimulation openmp

# MPI (wiele procesów)
mpirun -np 4 ./ParticleSimulation mpi

# CUDA (GPU)
./ParticleSimulation cuda
```

### Sterowanie:

- **Klawisze 1-4**: Przełączanie między trybami (Serial, OpenMP, MPI, CUDA)
- **ESC / Zamknięcie okna**: Wyjście z programu

## Struktura Projektu

```
projekt_simple/
├── CMakeLists.txt          # Konfiguracja CMake
├── README.md               # Ten plik
├── main.cpp                # Pętla główna i interfejs SFML
└── src/
    ├── Particle.h          # Definicja klasy Particle
    ├── Simulation.h        # Nagłówek klasy Simulation
    ├── Simulation.cpp      # Implementacja symulacji (Serial, OpenMP, MPI)
    ├── cuda_kernels.h      # Deklaracje kerneli CUDA
    └── cuda_kernels.cu     # Implementacja kerneli CUDA
```

## Szczegóły Implementacji

### Optymalizacja Kolizji (Spatial Grid)

Zamiast sprawdzać wszystkie pary cząstek (O(N²)), przestrzeń jest podzielona na siatkę komórek. Każda cząstka jest przypisana do komórki i sprawdzamy kolizje tylko z cząstkami w tej samej i sąsiednich komórkach. To redukuje złożoność do O(N) przy odpowiedniej gęstości.

### OpenMP

Zrównoleglenie pętli przetwarzających cząstki:
- Aktualizacja pozycji
- Dodawanie losowego ruchu
- Sprawdzanie kolizji ze ściankami
- Detekcja kolizji w komórkach siatki

Wykorzystuje dyrektywy `#pragma omp parallel for` z automatycznym podziałem pracy między wątki.

### MPI

Dekompozycja domeny - plansza jest dzielona na bloki, każdy proces MPI obsługuje swój blok. Implementuje mechanizm ghost cells dla cząstek na granicach.

**Uwaga**: Pełna implementacja MPI wymaga dodatkowej logiki komunikacji międzyprocesowej (obecnie placeholder).

### CUDA

Akceleracja GPU dla:
- Obliczania wektorów ruchu
- Aktualizacji pozycji
- Sprawdzania kolizji ze ściankami
- Detekcji kolizji w ramach kafli siatki

Każdy blok wątków CUDA przetwarza grupę cząstek lub komórek siatki.

## Analiza Wydajności

Aby zmierzyć wydajność różnych implementacji, obserwuj FPS wyświetlane w tytule okna. Możesz zwiększyć liczbę cząstek w `main.cpp`:

```cpp
const int NUM_PARTICLES = 1000; // Zmień na 5000, 10000, etc.
```

### Spodziewane rezultaty:
- **Serial**: Punkt odniesienia
- **OpenMP**: 2-8x szybszy (zależy od liczby rdzeni CPU)
- **MPI**: Podobnie do OpenMP, lecz z narzutem komunikacji
- **CUDA**: 10-100x szybszy przy dużej liczbie cząstek (>10000)

## Rozwiązywanie Problemów

### SFML nie znaleziony
- Upewnij się, że SFML jest zainstalowany i CMake może go znaleźć
- Windows: Ustaw `SFML_DIR` do katalogu z `SFMLConfig.cmake`

### OpenMP nie działa
- GCC/Clang: Upewnij się że kompilator wspiera OpenMP
- MSVC: Włącz OpenMP w ustawieniach projektu
- Ustaw zmienną środowiskową: `export OMP_NUM_THREADS=8`

### CUDA błędy kompilacji
- Sprawdź czy `nvcc` jest w PATH
- Zweryfikuj czy architektura GPU jest wspierana w CMakeLists.txt
- Upewnij się że masz kompatybilną kartę NVIDIA

### MPI nie uruchamia się
- Upewnij się że MPI jest zainstalowany: `mpirun --version`
- Użyj odpowiedniej liczby procesów: `mpirun -np 4 ./ParticleSimulation mpi`

## Dalszy Rozwój

- [ ] Pełna implementacja MPI z przekazywaniem cząstek między procesami
- [ ] Zaawansowana wizualizacja (heat maps, trajektorie)
- [ ] Eksport danych do analizy wydajności
- [ ] Więcej rodzajów interakcji między cząstkami (grawitacja, ładunki)
- [ ] Adaptacyjna siatka dla niejednorodnych rozkładów cząstek
- [ ] Wsparcie dla OpenCL (alternatywa dla CUDA na AMD)

## Licencja

Projekt edukacyjny - dowolne użycie dozwolone.

## Autor

Bartosz Szarlowicz - Projekt na przedmiot Programowanie Równoległe i Rozproszone

---

**Uwaga**: To jest projekt demonstracyjny dla celów edukacyjnych. Implementacje równoległe pokazują koncepty, ale mogą wymagać dalszej optymalizacji dla produkcyjnego użycia.

