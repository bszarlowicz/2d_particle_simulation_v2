# Szybki Start - Particle Simulation 2D

## 5-minutowy przewodnik uruchomienia projektu

### Krok 1: Sprawdź zależności

**Minimalne wymagania** (do podstawowego działania):
```bash
cmake --version  # >= 3.18
g++ --version    # lub inny kompilator C++17
```

**SFML** (obowiązkowe):
- Linux: `sudo apt-get install libsfml-dev`
- macOS: `brew install sfml`
- Windows: Użyj vcpkg lub pobierz z https://www.sfml-dev.org/

### Krok 2: Sklonuj/Pobierz projekt

```bash
cd projekt_simple
```

### Krok 3: Kompiluj

**Linux/macOS**:
```bash
chmod +x build.sh
./build.sh
```

**Windows (Visual Studio)**:
```cmd
build.bat
```

**Windows (MinGW)**:
```bash
mkdir build && cd build
cmake .. -G "MinGW Makefiles"
mingw32-make -j4
```

### Krok 4: Uruchom!

**Linux/macOS**:
```bash
./build/ParticleSimulation serial
```

**Windows**:
```cmd
build\Release\ParticleSimulation.exe serial
```

### Krok 5: Przetestuj różne tryby

```bash
# Serial (jednowątkowy - punkt odniesienia)
./build/ParticleSimulation serial

# OpenMP (wielowątkowy - jeśli dostępne)
./build/ParticleSimulation openmp

# MPI (wiele procesów - jeśli zainstalowane)
mpirun -np 4 ./build/ParticleSimulation mpi

# CUDA (GPU - jeśli masz kartę NVIDIA i CUDA)
./build/ParticleSimulation cuda
```

## Szybkie FAQ

### Q: Nie mam CUDA/MPI/OpenMP - czy projekt będzie działać?
**A:** Tak! Projekt automatycznie wykryje dostępne biblioteki. Minimum to SFML + C++17. Reszta jest opcjonalna.

### Q: Jak zmienić liczbę cząstek?
**A:** Edytuj `main.cpp`, linijka ~24:
```cpp
const int NUM_PARTICLES = 500;  // Zmień na np. 1000, 5000
```

### Q: Jak przełączać tryby podczas działania?
**A:** Użyj klawiszy:
- **1** - Serial
- **2** - OpenMP
- **3** - MPI
- **4** - CUDA

### Q: Program nie kompiluje się
**A:** 
1. Sprawdź czy masz wszystkie wymagane zależności
2. Zobacz pełne instrukcje w `INSTALL.md`
3. Sprawdź output CMake - pokaże co jest dostępne

### Q: Jak zmierzyć wydajność?
**A:** Obserwuj FPS w tytule okna. Wyższe = lepsze. Możesz też użyć:
```bash
./run_benchmarks.sh
```

## Pierwsze eksperymenty

### Eksperyment 1: Porównaj Serial vs OpenMP
```bash
# Terminal 1
./build/ParticleSimulation serial

# Terminal 2  
./build/ParticleSimulation openmp
```
Porównaj FPS. OpenMP powinien być 3-6x szybszy.

### Eksperyment 2: Wpływ liczby cząstek
Zmień `NUM_PARTICLES` w `main.cpp` na:
- 100 (bardzo szybko)
- 500 (płynnie)
- 1000 (zauważalne spowolnienie w Serial)
- 5000 (duża różnica między Serial a OpenMP)

### Eksperyment 3: Włącz/wyłącz siatkę
W `Simulation.cpp`, konstruktor, linijka ~17:
```cpp
use_grid(true)  // Zmień na false i porównaj wydajność
```

Bez siatki: O(N²) - wolne przy N > 200
Z siatką: O(N) - szybkie nawet przy N > 5000

## Następne kroki

1. **Przeczytaj README.md** - Pełna dokumentacja projektu
2. **Zobacz TECHNICAL.md** - Szczegóły implementacji
3. **Eksperymentuj z kodem** - Zmień parametry fizyki, kolory, prędkości
4. **Zaawansowana instalacja** - Zobacz INSTALL.md dla MPI/CUDA

## Struktura projektu w pigułce

```
projekt_simple/
├── main.cpp              ← Pętla główna, okno SFML
├── src/
│   ├── Particle.h        ← Klasa cząstki
│   ├── Simulation.h      ← Nagłówek symulacji
│   ├── Simulation.cpp    ← Logika (Serial, OpenMP, MPI)
│   ├── cuda_kernels.h    ← Deklaracje GPU
│   └── cuda_kernels.cu   ← Implementacja GPU
├── CMakeLists.txt        ← Konfiguracja budowania
└── README.md             ← Dokumentacja główna
```

## Wskazówki optymalizacji

### Dla laptopów:
```cpp
// main.cpp
const int NUM_PARTICLES = 200;  // Mniej cząstek
window.setFramerateLimit(30);  // Niższy FPS
```

### Dla mocnych PC:
```cpp
const int NUM_PARTICLES = 2000;
window.setFramerateLimit(144);
```

### Dla GPU (CUDA):
```cpp
const int NUM_PARTICLES = 10000;  // CUDA radzi sobie z dużą liczbą
```

## Rozwiązywanie problemów - Szybkie Fix'y

### "SFML not found"
```bash
# Ubuntu/Debian
sudo apt-get install libsfml-dev

# macOS
brew install sfml

# Windows - vcpkg
vcpkg install sfml:x64-windows
```

### "OpenMP not available"
To normalne! Projekt użyje Serial mode. Jeśli chcesz OpenMP:
```bash
# Linux
sudo apt-get install libomp-dev

# macOS
brew install libomp
```

### Niska wydajność
1. Kompiluj w trybie Release: `cmake .. -DCMAKE_BUILD_TYPE=Release`
2. Włącz optymalizacje: `-O3` (już ustawione w CMakeLists.txt)
3. Użyj trybu OpenMP lub CUDA
4. Zmniejsz liczbę cząstek

### Okno się nie otwiera
- Windows: Upewnij się że DLL-ki SFML są w PATH lub w tym samym katalogu
- Linux: Sprawdź czy X11 działa: `echo $DISPLAY`
- Może brakować `libsfml-graphics.so` - zainstaluj SFML ponownie

## Gotowe szablony uruchomienia

### Szybki test wydajności
```bash
# Zapisz jako test.sh
echo "Testing Serial..."
timeout 5 ./build/ParticleSimulation serial 2>/dev/null &
sleep 5
echo "Testing OpenMP..."
timeout 5 ./build/ParticleSimulation openmp 2>/dev/null &
sleep 5
echo "Done! Compare FPS values"
```

### Continuous benchmark
```bash
# Uruchom wszystkie tryby po kolei, 10s każdy
for mode in serial openmp mpi cuda; do
    echo "=== Testing $mode ==="
    timeout 10 ./build/ParticleSimulation $mode
done
```

## Dalsze informacje

- 📖 **Pełna dokumentacja**: README.md
- 🔧 **Instalacja zależności**: INSTALL.md  
- 📊 **Szczegóły techniczne**: TECHNICAL.md
- 🎯 **Reguły projektu**: .cursorrules

---

**Miłej zabawy z symulacją! 🚀**

Jeśli masz pytania lub problemy, sprawdź dokumentację lub otwórz issue.

