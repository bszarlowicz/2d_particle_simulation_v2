#include "cuda_kernels.h"
#include <cuda_runtime.h>
#include <curand_kernel.h>
#include <device_launch_parameters.h>
#include <cmath>
#include <cstdio>

#define CUDA_CHECK(call) \
    do { \
        cudaError_t error = call; \
        if (error != cudaSuccess) { \
            fprintf(stderr, "CUDA error at %s:%d: %s\n", __FILE__, __LINE__, \
                    cudaGetErrorString(error)); \
        } \
    } while(0)

// Kernel: Update particle positions
__global__ void kernel_update_positions(ParticleData* particles, int num_particles, float dt) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < num_particles) {
        particles[idx].pos_x += particles[idx].vel_x * dt;
        particles[idx].pos_y += particles[idx].vel_y * dt;
    }
}

// Kernel: Add random movement to particles
__global__ void kernel_add_random_movement(ParticleData* particles, int num_particles, 
                                          float dt, unsigned int seed) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < num_particles) {
        curandState state;
        curand_init(seed, idx, 0, &state);
        
        float fx = curand_uniform(&state) * 100.0f - 50.0f;
        float fy = curand_uniform(&state) * 100.0f - 50.0f;
        
        particles[idx].vel_x += fx * dt;
        particles[idx].vel_y += fy * dt;
        
        // Limit velocity
        float speed_sq = particles[idx].vel_x * particles[idx].vel_x + 
                        particles[idx].vel_y * particles[idx].vel_y;
        float max_speed = 300.0f;
        float max_speed_sq = max_speed * max_speed;
        
        if (speed_sq > max_speed_sq) {
            float speed = sqrtf(speed_sq);
            float scale = max_speed / speed;
            particles[idx].vel_x *= scale;
            particles[idx].vel_y *= scale;
        }
    }
}

// Kernel: Check wall collisions
__global__ void kernel_check_wall_collisions(ParticleData* particles, int num_particles,
                                            float width, float height) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < num_particles) {
        ParticleData& p = particles[idx];
        
        // Left wall
        if (p.pos_x - p.radius < 0) {
            p.pos_x = p.radius;
            p.vel_x = fabsf(p.vel_x);
        }
        // Right wall
        if (p.pos_x + p.radius > width) {
            p.pos_x = width - p.radius;
            p.vel_x = -fabsf(p.vel_x);
        }
        // Top wall
        if (p.pos_y - p.radius < 0) {
            p.pos_y = p.radius;
            p.vel_y = fabsf(p.vel_y);
        }
        // Bottom wall
        if (p.pos_y + p.radius > height) {
            p.pos_y = height - p.radius;
            p.vel_y = -fabsf(p.vel_y);
        }
    }
}

// Kernel: Build grid by assigning particles to cells
__global__ void kernel_assign_particles_to_cells(ParticleData* particles, int* cell_indices,
                                                 int num_particles, float cell_size,
                                                 int grid_width, int grid_height) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < num_particles) {
        int gx = (int)(particles[idx].pos_x / cell_size);
        int gy = (int)(particles[idx].pos_y / cell_size);
        
        gx = min(max(gx, 0), grid_width - 1);
        gy = min(max(gy, 0), grid_height - 1);
        
        cell_indices[idx] = gy * grid_width + gx;
    }
}

// Kernel: Check particle collisions within grid cells
__global__ void kernel_check_particle_collisions_grid(ParticleData* particles, 
                                                     int* particle_indices,
                                                     int* cell_start, 
                                                     int* cell_end,
                                                     int num_cells,
                                                     int grid_width,
                                                     int grid_height) {
    int cell_idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (cell_idx >= num_cells) return;
    
    int start = cell_start[cell_idx];
    int end = cell_end[cell_idx];
    
    if (start == -1) return;
    
    int gx = cell_idx % grid_width;
    int gy = cell_idx / grid_width;
    
    // Check collisions within cell
    for (int i = start; i < end; ++i) {
        int idx1 = particle_indices[i];
        ParticleData& p1 = particles[idx1];
        
        for (int j = i + 1; j < end; ++j) {
            int idx2 = particle_indices[j];
            ParticleData& p2 = particles[idx2];
            
            float dx = p2.pos_x - p1.pos_x;
            float dy = p2.pos_y - p1.pos_y;
            float dist_sq = dx * dx + dy * dy;
            float min_dist = p1.radius + p2.radius;
            float min_dist_sq = min_dist * min_dist;
            
            if (dist_sq < min_dist_sq && dist_sq > 0.0001f) {
                float dist = sqrtf(dist_sq);
                float nx = dx / dist;
                float ny = dy / dist;
                
                // Separate particles
                float overlap = min_dist - dist;
                float separation = overlap * 0.5f;
                p1.pos_x -= nx * separation;
                p1.pos_y -= ny * separation;
                p2.pos_x += nx * separation;
                p2.pos_y += ny * separation;
                
                // Elastic collision
                float dvx = p2.vel_x - p1.vel_x;
                float dvy = p2.vel_y - p1.vel_y;
                float vel_along_normal = dvx * nx + dvy * ny;
                
                if (vel_along_normal < 0) {
                    float restitution = 0.9f;
                    float impulse_x = nx * vel_along_normal * restitution;
                    float impulse_y = ny * vel_along_normal * restitution;
                    
                    p1.vel_x += impulse_x;
                    p1.vel_y += impulse_y;
                    p2.vel_x -= impulse_x;
                    p2.vel_y -= impulse_y;
                    
                    p1.collision_counter++;
                    p2.collision_counter++;
                }
            }
        }
    }
    
    // Check collisions with neighboring cells
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dy == 0) continue;
            
            int nx = gx + dx;
            int ny = gy + dy;
            
            if (nx >= 0 && nx < grid_width && ny >= 0 && ny < grid_height) {
                int neighbor_idx = ny * grid_width + nx;
                int n_start = cell_start[neighbor_idx];
                int n_end = cell_end[neighbor_idx];
                
                if (n_start == -1) continue;
                
                for (int i = start; i < end; ++i) {
                    int idx1 = particle_indices[i];
                    ParticleData& p1 = particles[idx1];
                    
                    for (int j = n_start; j < n_end; ++j) {
                        int idx2 = particle_indices[j];
                        ParticleData& p2 = particles[idx2];
                        
                        float dx_p = p2.pos_x - p1.pos_x;
                        float dy_p = p2.pos_y - p1.pos_y;
                        float dist_sq = dx_p * dx_p + dy_p * dy_p;
                        float min_dist = p1.radius + p2.radius;
                        float min_dist_sq = min_dist * min_dist;
                        
                        if (dist_sq < min_dist_sq && dist_sq > 0.0001f) {
                            float dist = sqrtf(dist_sq);
                            float nx_p = dx_p / dist;
                            float ny_p = dy_p / dist;
                            
                            float overlap = min_dist - dist;
                            float separation = overlap * 0.5f;
                            p1.pos_x -= nx_p * separation;
                            p1.pos_y -= ny_p * separation;
                            p2.pos_x += nx_p * separation;
                            p2.pos_y += ny_p * separation;
                            
                            float dvx = p2.vel_x - p1.vel_x;
                            float dvy = p2.vel_y - p1.vel_y;
                            float vel_along_normal = dvx * nx_p + dvy * ny_p;
                            
                            if (vel_along_normal < 0) {
                                float restitution = 0.9f;
                                float impulse_x = nx_p * vel_along_normal * restitution;
                                float impulse_y = ny_p * vel_along_normal * restitution;
                                
                                p1.vel_x += impulse_x;
                                p1.vel_y += impulse_y;
                                p2.vel_x -= impulse_x;
                                p2.vel_y -= impulse_y;
                                
                                p1.collision_counter++;
                                p2.collision_counter++;
                            }
                        }
                    }
                }
            }
        }
    }
}

// Host function implementations
extern "C" {

void cuda_update_positions(ParticleData* particles, int num_particles, float dt) {
    int threads = 256;
    int blocks = (num_particles + threads - 1) / threads;
    kernel_update_positions<<<blocks, threads>>>(particles, num_particles, dt);
    CUDA_CHECK(cudaDeviceSynchronize());
}

void cuda_add_random_movement(ParticleData* particles, int num_particles, float dt, unsigned int seed) {
    int threads = 256;
    int blocks = (num_particles + threads - 1) / threads;
    kernel_add_random_movement<<<blocks, threads>>>(particles, num_particles, dt, seed);
    CUDA_CHECK(cudaDeviceSynchronize());
}

void cuda_check_wall_collisions(ParticleData* particles, int num_particles, 
                                float width, float height) {
    int threads = 256;
    int blocks = (num_particles + threads - 1) / threads;
    kernel_check_wall_collisions<<<blocks, threads>>>(particles, num_particles, width, height);
    CUDA_CHECK(cudaDeviceSynchronize());
}

void cuda_build_grid(ParticleData* particles, GridData* grid, int num_particles,
                     float width, float height) {
    // This is a placeholder - full implementation would require sorting
    int threads = 256;
    int blocks = (num_particles + threads - 1) / threads;
    kernel_assign_particles_to_cells<<<blocks, threads>>>(
        particles, grid->particle_indices, num_particles, 
        grid->cell_size, grid->grid_width, grid->grid_height);
    CUDA_CHECK(cudaDeviceSynchronize());
}

void cuda_check_particle_collisions(ParticleData* particles, GridData* grid) {
    int threads = 256;
    int blocks = (grid->num_cells + threads - 1) / threads;
    kernel_check_particle_collisions_grid<<<blocks, threads>>>(
        particles, grid->particle_indices, grid->cell_start, grid->cell_end,
        grid->num_cells, grid->grid_width, grid->grid_height);
    CUDA_CHECK(cudaDeviceSynchronize());
}

} // extern "C"

