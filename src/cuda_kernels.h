#ifndef CUDA_KERNELS_H
#define CUDA_KERNELS_H

#ifdef __CUDACC__
#define CUDA_CALLABLE __host__ __device__
#else
#define CUDA_CALLABLE
#endif

struct ParticleData {
    float pos_x, pos_y;
    float vel_x, vel_y;
    float radius;
    int collision_counter;
};

struct GridData {
    int* particle_indices;
    int* cell_start;
    int* cell_end;
    int num_cells;
    int num_particles;
    float cell_size;
    int grid_width;
    int grid_height;
};

#ifdef __CUDACC__

// CUDA kernel declarations
extern "C" {
    void cuda_update_positions(ParticleData* particles, int num_particles, float dt);
    
    void cuda_add_random_movement(ParticleData* particles, int num_particles, float dt, unsigned int seed);
    
    void cuda_check_wall_collisions(ParticleData* particles, int num_particles, 
                                    float width, float height);
    
    void cuda_build_grid(ParticleData* particles, GridData* grid, int num_particles,
                        float width, float height);
    
    void cuda_check_particle_collisions(ParticleData* particles, GridData* grid);
}

#else

// Host-side stubs when CUDA is not available
inline void cuda_update_positions(ParticleData*, int, float) {}
inline void cuda_add_random_movement(ParticleData*, int, float, unsigned int) {}
inline void cuda_check_wall_collisions(ParticleData*, int, float, float) {}
inline void cuda_build_grid(ParticleData*, GridData*, int, float, float) {}
inline void cuda_check_particle_collisions(ParticleData*, GridData*) {}

#endif

#endif // CUDA_KERNELS_H

