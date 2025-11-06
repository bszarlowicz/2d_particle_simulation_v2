# Szczegółowe Instrukcje Instalacji Zależności

## Spis treści
- [Windows](#windows)
- [Linux](#linux)
- [macOS](#macos)
- [Weryfikacja instalacji](#weryfikacja-instalacji)

---

## Windows

### Metoda 1: Visual Studio + vcpkg (Rekomendowana)

#### 1. Visual Studio 2019/2022
Pobierz i zainstaluj Visual Studio Community (darmowe):
https://visualstudio.microsoft.com/downloads/

Wybierz workloads:
- Desktop development with C++
- (Opcjonalnie) CUDA development

#### 2. CMake
```powershell
# Pobierz z oficjalnej strony:
https://cmake.org/download/

# Lub użyj Chocolatey:
choco install cmake
```

#### 3. SFML przez vcpkg
```powershell
# Zainstaluj vcpkg
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat

# Zainstaluj SFML
.\vcpkg install sfml:x64-windows

# Zintegruj z Visual Studio
.\vcpkg integrate install
```

#### 4. OpenMP
OpenMP jest wbudowane w Visual Studio. Aby włączyć:
- Project Properties → C/C++ → Language → OpenMP Support → Yes (/openmp)

#### 5. MPI (Microsoft MPI)
```powershell
# Pobierz i zainstaluj:
https://docs.microsoft.com/en-us/message-passing-interface/microsoft-mpi

# Lub użyj instalatora:
# 1. msmpisetup.exe - runtime
# 2. msmpisdk.msi - development SDK
```

#### 6. CUDA (dla kart NVIDIA)
```powershell
# Pobierz CUDA Toolkit:
https://developer.nvidia.com/cuda-downloads

# Wybierz wersję zgodną z Twoją kartą graficzną
# Sprawdź kompatybilność: https://developer.nvidia.com/cuda-gpus
```

### Metoda 2: MinGW + MSYS2

#### 1. Zainstaluj MSYS2
```bash
# Pobierz z: https://www.msys2.org/
# Uruchom MSYS2 MINGW64

# Aktualizuj system
pacman -Syu

# Zainstaluj narzędzia
pacman -S mingw-w64-x86_64-gcc
pacman -S mingw-w64-x86_64-cmake
pacman -S mingw-w64-x86_64-make
```

#### 2. Zainstaluj zależności
```bash
# SFML
pacman -S mingw-w64-x86_64-sfml

# OpenMP (wbudowane w GCC)
# Nie wymaga dodatkowej instalacji

# MPI
pacman -S mingw-w64-x86_64-msmpi
```

### Kompilacja na Windows

#### Visual Studio:
```cmd
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64 -DCMAKE_TOOLCHAIN_FILE=C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build . --config Release
```

#### MinGW:
```bash
mkdir build
cd build
cmake .. -G "MinGW Makefiles"
mingw32-make -j4
```

---

## Linux

### Ubuntu/Debian

#### 1. Podstawowe narzędzia
```bash
sudo apt-get update
sudo apt-get install build-essential cmake git
```

#### 2. SFML
```bash
sudo apt-get install libsfml-dev
```

#### 3. OpenMP
```bash
# GCC zazwyczaj ma wbudowane OpenMP
# Jeśli nie, zainstaluj:
sudo apt-get install libomp-dev
```

#### 4. MPI
```bash
# OpenMPI (rekomendowane)
sudo apt-get install libopenmpi-dev openmpi-bin

# Lub MPICH
sudo apt-get install libmpich-dev mpich
```

#### 5. CUDA (dla kart NVIDIA)
```bash
# Sprawdź czy masz kartę NVIDIA
lspci | grep -i nvidia

# Zainstaluj CUDA Toolkit
# Metoda 1: Z repozytorium Ubuntu
sudo apt-get install nvidia-cuda-toolkit

# Metoda 2: Z oficjalnej strony NVIDIA (nowsza wersja)
wget https://developer.download.nvidia.com/compute/cuda/repos/ubuntu2204/x86_64/cuda-keyring_1.0-1_all.deb
sudo dpkg -i cuda-keyring_1.0-1_all.deb
sudo apt-get update
sudo apt-get install cuda

# Dodaj CUDA do PATH
echo 'export PATH=/usr/local/cuda/bin:$PATH' >> ~/.bashrc
echo 'export LD_LIBRARY_PATH=/usr/local/cuda/lib64:$LD_LIBRARY_PATH' >> ~/.bashrc
source ~/.bashrc
```

### Fedora/RHEL/CentOS

#### 1. Podstawowe narzędzia
```bash
sudo dnf install gcc gcc-c++ cmake git
```

#### 2. SFML
```bash
sudo dnf install SFML-devel
```

#### 3. OpenMP
```bash
sudo dnf install libomp-devel
```

#### 4. MPI
```bash
sudo dnf install openmpi-devel
# Aktywuj environment
module load mpi/openmpi-x86_64
```

#### 5. CUDA
```bash
# Sprawdź: https://developer.nvidia.com/cuda-downloads
# Wybierz odpowiednią dystrybucję i postępuj zgodnie z instrukcjami
```

### Arch Linux

```bash
sudo pacman -S base-devel cmake git
sudo pacman -S sfml
sudo pacman -S openmp
sudo pacman -S openmpi
# CUDA: sudo pacman -S cuda
```

### Kompilacja na Linux

```bash
./build.sh

# Lub manualnie:
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

---

## macOS

### 1. Xcode Command Line Tools
```bash
xcode-select --install
```

### 2. Homebrew
```bash
# Jeśli nie masz Homebrew:
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

### 3. CMake
```bash
brew install cmake
```

### 4. SFML
```bash
brew install sfml
```

### 5. OpenMP (Clang nie ma wbudowanego OpenMP)
```bash
brew install libomp

# Podczas kompilacji możesz potrzebować:
export OpenMP_ROOT=$(brew --prefix)/opt/libomp
```

### 6. MPI
```bash
brew install open-mpi
```

### 7. CUDA
**UWAGA**: CUDA nie jest wspierane na macOS od wersji 10.14 (Mojave)!

Dla nowszych macOS (M1/M2), alternatywą jest Metal, ale wymaga przepisania kerneli.

### Kompilacja na macOS

```bash
./build.sh

# Lub z eksplicytnym OpenMP:
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release -DOpenMP_ROOT=$(brew --prefix)/opt/libomp
make -j$(sysctl -n hw.ncpu)
```

---

## Weryfikacja Instalacji

### Sprawdź zainstalowane pakiety

#### CMake:
```bash
cmake --version
# Powinno być >= 3.18
```

#### Kompilator C++:
```bash
# Linux/macOS:
g++ --version
# Windows (MinGW):
g++ --version
# Windows (MSVC):
cl
```

#### SFML:
```bash
# Linux:
pkg-config --modversion sfml-graphics

# macOS:
brew list sfml

# Windows: Sprawdź w vcpkg
vcpkg list
```

#### OpenMP:
```cpp
// Test program: test_openmp.cpp
#include <omp.h>
#include <iostream>

int main() {
    #pragma omp parallel
    {
        #pragma omp single
        std::cout << "Number of threads: " << omp_get_num_threads() << std::endl;
    }
    return 0;
}

// Kompilacja:
// g++ -fopenmp test_openmp.cpp -o test_openmp
// ./test_openmp
```

#### MPI:
```bash
mpirun --version
# lub
mpiexec --version
```

#### CUDA:
```bash
nvcc --version
nvidia-smi
```

### Test kompilacji projektu

```bash
# Sklonuj/pobierz projekt
cd projekt_simple

# Kompiluj
./build.sh  # Linux/macOS
# lub
build.bat  # Windows

# Uruchom test
./build/ParticleSimulation serial
```

## Rozwiązywanie Problemów

### Problem: CMake nie znajduje SFML
```bash
# Linux: Sprawdź czy zainstalowany jest sfml-config.cmake
find /usr -name "SFMLConfig.cmake"

# Windows: Ustaw CMAKE_PREFIX_PATH
cmake .. -DCMAKE_PREFIX_PATH="C:/path/to/SFML"

# Lub użyj vcpkg
cmake .. -DCMAKE_TOOLCHAIN_FILE=C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
```

### Problem: OpenMP nie działa
```bash
# Sprawdź czy kompilator wspiera OpenMP
echo -e '#include <omp.h>\nint main(){return 0;}' | g++ -fopenmp -x c++ - -o /dev/null

# Dla Clang na macOS:
brew install libomp
export LDFLAGS="-L/usr/local/opt/libomp/lib"
export CPPFLAGS="-I/usr/local/opt/libomp/include"
```

### Problem: MPI nie uruchamia się
```bash
# Sprawdź instalację
which mpirun
which mpiexec

# Test prosty
mpirun -np 4 hostname

# Jeśli błąd "no slots available":
mpirun --oversubscribe -np 4 ./ParticleSimulation mpi
```

### Problem: CUDA nie kompiluje
```bash
# Sprawdź czy nvcc jest w PATH
nvcc --version

# Sprawdź architekturę GPU
nvidia-smi --query-gpu=compute_cap --format=csv

# Dostosuj CMAKE_CUDA_ARCHITECTURES w CMakeLists.txt
# Dla GTX 1080: "61"
# Dla RTX 2080: "75"
# Dla RTX 3080: "86"
```

### Problem: Linking errors (undefined references)
```bash
# Upewnij się, że wszystkie biblioteki są zlinkowane
# Sprawdź output CMake:
cmake .. 2>&1 | grep "Found"

# Jeśli brak biblioteki, zainstaluj ją i wyczyść cache:
rm -rf build
mkdir build && cd build
cmake ..
```

## Dodatkowe Wskazówki

### Dla Windows użytkowników:
- Używaj **x64** (64-bit) wersji wszystkiego
- Upewnij się że PATH zawiera katalogi z DLL-ami SFML
- Dla CUDA, zainstaluj najnowsze sterowniki NVIDIA

### Dla Linux użytkowników:
- Jeśli używasz NVIDIA, zainstaluj proprietary drivers
- Dla CUDA, może być potrzebny reboot po instalacji
- Upewnij się że user ma dostęp do `/dev/nvidia*`

### Dla macOS użytkowników:
- Przy problemach z OpenMP, użyj GCC zamiast Clang: `brew install gcc`
- Kompiluj z: `cmake .. -DCMAKE_C_COMPILER=gcc-13 -DCMAKE_CXX_COMPILER=g++-13`
- CUDA nie jest dostępne - projekt będzie działał bez niego

## Pomoc

Jeśli nadal masz problemy:
1. Sprawdź output CMake dokładnie
2. Zainstaluj brakujące pakiety
3. Upewnij się że używasz kompatybilnych wersji
4. Dla CUDA: Sprawdź CUDA Compatibility Guide

