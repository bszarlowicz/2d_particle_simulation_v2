# Szczegóły Techniczne Implementacji

## Architektura Projektu

### Klasa Particle

Reprezentuje pojedynczą cząstkę w symulacji:
- **Pozycja i prędkość**: Wektory 2D (SFML)
- **Promień**: Stała wielkość dla wszystkich cząstek
- **Kolor**: Zmienia się przy kolizjach
- **Licznik kolizji**: Śledzi liczbę zderzeń

### Klasa Simulation

Główna klasa zarządzająca symulacją:

#### Metody publiczne:
- `update(float dt, SimulationMode mode)` - Główna pętla symulacji
- `draw(sf::RenderWindow& window)` - Renderowanie cząstek

#### Implementacje równoległe:
- `update_serial(float dt)` - Punkt odniesienia
- `update_openmp(float dt)` - Wielowątkowość
- `update_mpi(float dt)` - Wiele procesów
- `update_cuda(float dt)` - GPU

## Optymalizacja Detekcji Kolizji

### Problem O(N²)

Naiwna implementacja sprawdza każdą parę cząstek:
```cpp
for (int i = 0; i < N; i++)
    for (int j = i+1; j < N; j++)
        check_collision(particles[i], particles[j]);
```

**Złożoność**: O(N²) - nieakceptowalne dla N > 10000

### Rozwiązanie: Spatial Partitioning (Siatka)

Dzielimy przestrzeń na komórki siatki:
```
Grid Cell Size = particle_radius * 4
```

Algorytm:
1. Wyczyść siatkę
2. Przypisz każdą cząstkę do odpowiedniej komórki
3. Dla każdej komórki:
   - Sprawdź kolizje wewnątrz komórki
   - Sprawdź kolizje z 8 sąsiednimi komórkami

**Złożoność**: O(N) przy równomiernym rozkładzie cząstek

### Implementacja w kodzie:

```cpp
// Zbuduj siatkę
void build_grid() {
    clear_grid();
    for (auto& particle : particles) {
        auto [gx, gy] = get_grid_coords(particle.position);
        grid[gy][gx].particles.push_back(&particle);
    }
}

// Sprawdź kolizje w siatce
void check_particle_collisions_grid() {
    for (int gy = 0; gy < grid_height; ++gy) {
        for (int gx = 0; gx < grid_width; ++gx) {
            // Kolizje wewnątrz komórki
            // ...
            // Kolizje z sąsiadami
            // ...
        }
    }
}
```

## Implementacja OpenMP

### Zrównoleglone sekcje:

1. **Dodawanie losowego ruchu**:
```cpp
#pragma omp parallel for
for (int i = 0; i < num_particles; ++i) {
    add_random_movement(particles[i], dt);
}
```

2. **Aktualizacja pozycji**:
```cpp
#pragma omp parallel for
for (int i = 0; i < num_particles; ++i) {
    particles[i].update(dt);
}
```

3. **Kolizje ze ściankami**:
```cpp
#pragma omp parallel for
for (int i = 0; i < num_particles; ++i) {
    check_wall_collisions(particles[i]);
}
```

4. **Kolizje w siatce**:
```cpp
#pragma omp parallel for collapse(2)
for (int gy = 0; gy < grid_height; ++gy) {
    for (int gx = 0; gx < grid_width; ++gx) {
        // Sprawdź kolizje w komórce [gy][gx]
    }
}
```

### Ustawienia OpenMP:

Kontrola liczby wątków:
```bash
export OMP_NUM_THREADS=8
./ParticleSimulation openmp
```

Domyślnie: wszystkie dostępne rdzenie

## Implementacja MPI

### Dekompozycja Domeny

Przestrzeń jest dzielona na bloki (domeny):
```
Process 0: [0, width/4)
Process 1: [width/4, width/2)
Process 2: [width/2, 3*width/4)
Process 3: [3*width/4, width)
```

### Komunikacja między procesami:

1. **Przekazywanie cząstek**: Gdy cząstka przekracza granicę domeny
2. **Ghost cells**: Kopie cząstek z sąsiednich domen dla kolizji na granicach

### Przepływ danych:

```cpp
// Każdy proces:
1. Aktualizuje swoje cząstki
2. Identyfikuje cząstki, które opuściły domenę
3. Wysyła je do sąsiednich procesów (MPI_Send)
4. Odbiera cząstki z sąsiadów (MPI_Recv)
5. Sprawdza kolizje lokalnie
```

### Protokół komunikacji:

```cpp
MPI_Send(&count, 1, MPI_INT, neighbor, tag, MPI_COMM_WORLD);
MPI_Send(data, count*4, MPI_FLOAT, neighbor, tag, MPI_COMM_WORLD);

MPI_Recv(&count, 1, MPI_INT, neighbor, tag, MPI_COMM_WORLD, &status);
MPI_Recv(data, count*4, MPI_FLOAT, neighbor, tag, MPI_COMM_WORLD, &status);
```

## Implementacja CUDA

### Struktura danych na GPU:

```cpp
struct ParticleData {
    float pos_x, pos_y;
    float vel_x, vel_y;
    float radius;
    int collision_counter;
};
```

### Kernele CUDA:

1. **Update Positions**:
```cuda
__global__ void kernel_update_positions(ParticleData* particles, int N, float dt) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < N) {
        particles[idx].pos_x += particles[idx].vel_x * dt;
        particles[idx].pos_y += particles[idx].vel_y * dt;
    }
}
```

2. **Random Movement**:
```cuda
__global__ void kernel_add_random_movement(ParticleData* particles, int N, float dt, uint seed) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < N) {
        curandState state;
        curand_init(seed, idx, 0, &state);
        // Dodaj losowe przyspieszenie
    }
}
```

3. **Wall Collisions**:
```cuda
__global__ void kernel_check_wall_collisions(ParticleData* particles, int N, 
                                             float width, float height) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < N) {
        // Odbicia od krawędzi
    }
}
```

### Konfiguracja wątków:

```cpp
int threads_per_block = 256;
int blocks = (num_particles + threads_per_block - 1) / threads_per_block;
kernel<<<blocks, threads_per_block>>>(params);
```

### Transfer danych CPU ↔ GPU:

```cpp
// Host -> Device
cudaMemcpy(d_particles, h_particles, size, cudaMemcpyHostToDevice);

// Wykonaj kernele
cuda_update_positions(d_particles, N, dt);
cuda_check_wall_collisions(d_particles, N, width, height);

// Device -> Host
cudaMemcpy(h_particles, d_particles, size, cudaMemcpyDeviceToHost);
```

## Analiza Wydajności

### Czynniki wpływające na wydajność:

1. **Liczba cząstek (N)**:
   - Serial/OpenMP: O(N) z siatką, O(N²) bez
   - CUDA: Skaluje liniowo do ~100k cząstek

2. **Rozmiar siatki**:
   - Zbyt duża: Wiele pustych komórek, overhead
   - Zbyt mała: Wiele cząstek na komórkę, kolizje O(N²)
   - Optymalna: `cell_size = 4 * particle_radius`

3. **Gęstość cząstek**:
   - Niska: Efektywna siatka
   - Wysoka: Więcej kolizji do sprawdzenia

### Spodziewane przyspieszenia:

| Implementacja | Przyspieszenie | Warunki |
|--------------|----------------|---------|
| Serial + Grid | 10-100x | vs Serial bez siatki |
| OpenMP (8 cores) | 4-6x | vs Serial z siatką |
| MPI (4 proc) | 2-3x | vs Serial z siatką |
| CUDA | 20-50x | N > 10000, z siatką |

### Wąskie gardła:

1. **Serial**: Kolizje O(N²)
2. **OpenMP**: Synchronizacja wątków, false sharing
3. **MPI**: Komunikacja między procesami
4. **CUDA**: Transfer CPU↔GPU, kolizje particle-particle

## Optymalizacje do rozważenia:

### Obecnie zaimplementowane:
- ✅ Spatial partitioning (siatka)
- ✅ Równoległość w pętlach (OpenMP)
- ✅ Dekompozycja domeny (MPI)
- ✅ Podstawowe kernele GPU (CUDA)

### Możliwe usprawnienia:
- [ ] **Sort & Sweep**: Sortowanie cząstek po współrzędnej dla lepszej lokalności
- [ ] **Shared memory w CUDA**: Przechowywanie komórek siatki w shared memory
- [ ] **Asynchroniczny transfer CUDA**: Overlapping obliczeń i transferów
- [ ] **Non-blocking MPI**: `MPI_Isend`/`MPI_Irecv` zamiast blocking
- [ ] **Adaptacyjna siatka**: Dynamiczne dopasowanie rozmiaru komórek
- [ ] **SIMD vectorization**: AVX/AVX2 dla CPU
- [ ] **Better load balancing**: Dynamiczny podział pracy w MPI

## Debugowanie i Profilowanie

### OpenMP:
```bash
# Włącz diagnostykę OpenMP
export OMP_DISPLAY_ENV=TRUE
./ParticleSimulation openmp
```

### MPI:
```bash
# Debugowanie z verbose output
mpirun -np 4 --verbose ./ParticleSimulation mpi

# Profilowanie
mpirun -np 4 --profile ./ParticleSimulation mpi
```

### CUDA:
```bash
# Sprawdź użycie GPU
nvidia-smi

# Profilowanie z nvprof
nvprof ./ParticleSimulation cuda

# Lub z Nsight Compute
ncu ./ParticleSimulation cuda
```

## Znane Ograniczenia

1. **MPI**: Wizualizacja działa tylko na procesie rank 0
2. **CUDA**: Kolizje particle-particle są wciąż na CPU (transfer overhead)
3. **Grid**: Nie adaptuje się do niejednorodnych rozkładów
4. **Fizyka**: Uproszczone kolizje elastyczne (bez masy, momentu pędu)
5. **Synchronizacja**: MPI brakuje globalnej synchronizacji dla wizualizacji

## Literatura i Zasoby

### Równoległość:
- OpenMP Specification: https://www.openmp.org/specifications/
- MPI Tutorial: https://mpitutorial.com/
- CUDA Programming Guide: https://docs.nvidia.com/cuda/

### Spatial Partitioning:
- "Spatial Hashing" - Paper by Teschner et al.
- "Real-Time Collision Detection" by Christer Ericson

### Optymalizacje:
- "The Art of Multiprocessor Programming" by Herlihy & Shavit
- "CUDA by Example" by Sanders & Kandrot

