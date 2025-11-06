#include "Simulation.h"
#include <cmath>
#include <algorithm>
#include <iostream>

#ifdef _OPENMP
#include <omp.h>
#endif

#ifdef HAVE_CUDA
#include "cuda_kernels.h"
#include <cuda_runtime.h>
#endif

#ifdef HAVE_MPI
#include <mpi.h>
#endif

Simulation::Simulation(float width, float height, int num_particles, float particle_radius)
    : bounds(width, height)
    , use_grid(true)
    , cell_size(particle_radius * 4.0f)
    , rng(std::random_device{}())
    , random_force(-50.0f, 50.0f)
{
    std::uniform_real_distribution<float> dist_x(particle_radius, width - particle_radius);
    std::uniform_real_distribution<float> dist_y(particle_radius, height - particle_radius);
    std::uniform_real_distribution<float> dist_vel(-100.0f, 100.0f);
    
    particles.reserve(num_particles);
    for (int i = 0; i < num_particles; ++i) {
        float x = dist_x(rng);
        float y = dist_y(rng);
        float vx = dist_vel(rng);
        float vy = dist_vel(rng);
        
        particles.emplace_back(x, y, vx, vy, particle_radius);
    }
    
    grid_width = static_cast<int>(std::ceil(width / cell_size));
    grid_height = static_cast<int>(std::ceil(height / cell_size));
    grid.resize(grid_height, std::vector<GridCell>(grid_width));
}

void Simulation::update(float dt, SimulationMode mode) {
    switch (mode) {
        case SimulationMode::SERIAL:
            update_serial(dt);
            break;
        case SimulationMode::OPENMP:
            update_openmp(dt);
            break;
        case SimulationMode::MPI:
            update_mpi(dt);
            break;
        case SimulationMode::CUDA:
            update_cuda(dt);
            break;
    }
}

void Simulation::update_serial(float dt) {
    // Add random movement
    for (auto& particle : particles) {
        add_random_movement(particle, dt);
    }
    
    // Update positions
    for (auto& particle : particles) {
        particle.update(dt);
    }
    
    // Check wall collisions
    for (auto& particle : particles) {
        check_wall_collisions(particle);
    }
    
    // Check particle-particle collisions
    if (use_grid) {
        build_grid();
        check_particle_collisions_grid();
    } else {
        check_particle_collisions_naive();
    }
}

void Simulation::update_openmp(float dt) {
#ifdef _OPENMP
    int num_particles = particles.size();
    
    // Add random movement (parallel)
    #pragma omp parallel for
    for (int i = 0; i < num_particles; ++i) {
        add_random_movement(particles[i], dt);
    }
    
    // Update positions (parallel)
    #pragma omp parallel for
    for (int i = 0; i < num_particles; ++i) {
        particles[i].update(dt);
    }
    
    // Check wall collisions (parallel)
    #pragma omp parallel for
    for (int i = 0; i < num_particles; ++i) {
        check_wall_collisions(particles[i]);
    }
    
    // Build grid and check collisions
    if (use_grid) {
        build_grid();
        
        // Parallel collision detection in grid cells
        #pragma omp parallel for collapse(2)
        for (int gy = 0; gy < grid_height; ++gy) {
            for (int gx = 0; gx < grid_width; ++gx) {
                auto& cell = grid[gy][gx];
                
                // Check collisions within cell
                for (size_t i = 0; i < cell.particles.size(); ++i) {
                    for (size_t j = i + 1; j < cell.particles.size(); ++j) {
                        handle_collision(*cell.particles[i], *cell.particles[j]);
                    }
                }
                
                // Check collisions with neighboring cells
                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        if (dx == 0 && dy == 0) continue;
                        
                        int nx = gx + dx;
                        int ny = gy + dy;
                        
                        if (nx >= 0 && nx < grid_width && ny >= 0 && ny < grid_height) {
                            auto& neighbor = grid[ny][nx];
                            for (auto* p1 : cell.particles) {
                                for (auto* p2 : neighbor.particles) {
                                    handle_collision(*p1, *p2);
                                }
                            }
                        }
                    }
                }
            }
        }
    } else {
        check_particle_collisions_naive();
    }
#else
    std::cout << "OpenMP not available, falling back to serial implementation\n";
    update_serial(dt);
#endif
}

void Simulation::update_mpi(float dt) {
#ifdef HAVE_MPI
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    if (size == 1) {
        // Only one process, use serial implementation
        update_serial(dt);
        return;
    }
    
    // Domain decomposition: divide the simulation area into blocks
    // For simplicity, we divide horizontally
    int blocks_x = size;
    int blocks_y = 1;
    
    float block_width = bounds.x / blocks_x;
    float block_height = bounds.y / blocks_y;
    
    int my_block_x = rank % blocks_x;
    int my_block_y = rank / blocks_x;
    
    float my_x_min = my_block_x * block_width;
    float my_x_max = (my_block_x + 1) * block_width;
    float my_y_min = my_block_y * block_height;
    float my_y_max = (my_block_y + 1) * block_height;
    
    // Separate particles into local and boundary particles
    std::vector<Particle> local_particles;
    std::vector<Particle> send_left, send_right;
    
    for (auto& p : particles) {
        // Add random movement
        add_random_movement(p, dt);
        
        // Update position
        p.update(dt);
        
        // Check wall collisions
        check_wall_collisions(p);
        
        // Check if particle belongs to this domain
        if (p.position.x >= my_x_min && p.position.x < my_x_max) {
            local_particles.push_back(p);
        } else if (p.position.x < my_x_min && rank > 0) {
            send_left.push_back(p);
        } else if (p.position.x >= my_x_max && rank < size - 1) {
            send_right.push_back(p);
        }
    }
    
    // Exchange boundary particles with neighbors
    std::vector<Particle> recv_left, recv_right;
    
    // Simple blocking send/receive (could be optimized with non-blocking)
    if (rank > 0) {
        // Send to left neighbor, receive from left neighbor
        int left_neighbor = rank - 1;
        int send_count = send_left.size();
        
        MPI_Send(&send_count, 1, MPI_INT, left_neighbor, 0, MPI_COMM_WORLD);
        
        if (send_count > 0) {
            // Send particle data (simplified - in real implementation use MPI_Type_create_struct)
            std::vector<float> send_data;
            for (const auto& p : send_left) {
                send_data.push_back(p.position.x);
                send_data.push_back(p.position.y);
                send_data.push_back(p.velocity.x);
                send_data.push_back(p.velocity.y);
            }
            MPI_Send(send_data.data(), send_data.size(), MPI_FLOAT, left_neighbor, 1, MPI_COMM_WORLD);
        }
        
        // Receive from left neighbor
        int recv_count;
        MPI_Recv(&recv_count, 1, MPI_INT, left_neighbor, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        
        if (recv_count > 0) {
            std::vector<float> recv_data(recv_count * 4);
            MPI_Recv(recv_data.data(), recv_data.size(), MPI_FLOAT, left_neighbor, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            
            for (int i = 0; i < recv_count; ++i) {
                Particle p(recv_data[i*4], recv_data[i*4+1], 
                          recv_data[i*4+2], recv_data[i*4+3], 
                          particles[0].radius);
                recv_left.push_back(p);
            }
        }
    }
    
    if (rank < size - 1) {
        // Send to right neighbor, receive from right neighbor
        int right_neighbor = rank + 1;
        int send_count = send_right.size();
        
        MPI_Send(&send_count, 1, MPI_INT, right_neighbor, 0, MPI_COMM_WORLD);
        
        if (send_count > 0) {
            std::vector<float> send_data;
            for (const auto& p : send_right) {
                send_data.push_back(p.position.x);
                send_data.push_back(p.position.y);
                send_data.push_back(p.velocity.x);
                send_data.push_back(p.velocity.y);
            }
            MPI_Send(send_data.data(), send_data.size(), MPI_FLOAT, right_neighbor, 1, MPI_COMM_WORLD);
        }
        
        int recv_count;
        MPI_Recv(&recv_count, 1, MPI_INT, right_neighbor, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        
        if (recv_count > 0) {
            std::vector<float> recv_data(recv_count * 4);
            MPI_Recv(recv_data.data(), recv_data.size(), MPI_FLOAT, right_neighbor, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            
            for (int i = 0; i < recv_count; ++i) {
                Particle p(recv_data[i*4], recv_data[i*4+1], 
                          recv_data[i*4+2], recv_data[i*4+3], 
                          particles[0].radius);
                recv_right.push_back(p);
            }
        }
    }
    
    // Combine local particles with received boundary particles
    particles = local_particles;
    particles.insert(particles.end(), recv_left.begin(), recv_left.end());
    particles.insert(particles.end(), recv_right.begin(), recv_right.end());
    
    // Check collisions locally
    if (use_grid) {
        build_grid();
        check_particle_collisions_grid();
    } else {
        check_particle_collisions_naive();
    }
    
    // Note: Full MPI implementation would require:
    // 1. Proper particle migration between processes
    // 2. Ghost cell exchange for boundary regions
    // 3. Global synchronization for visualization
    // 4. Load balancing
    
#else
    std::cout << "MPI not available, falling back to serial implementation\n";
    update_serial(dt);
#endif
}

void Simulation::update_cuda(float dt) {
#ifdef HAVE_CUDA
    // Convert particles to CUDA-compatible format
    std::vector<ParticleData> particle_data(particles.size());
    for (size_t i = 0; i < particles.size(); ++i) {
        particle_data[i].pos_x = particles[i].position.x;
        particle_data[i].pos_y = particles[i].position.y;
        particle_data[i].vel_x = particles[i].velocity.x;
        particle_data[i].vel_y = particles[i].velocity.y;
        particle_data[i].radius = particles[i].radius;
        particle_data[i].collision_counter = particles[i].collision_counter;
    }
    
    // Allocate device memory
    ParticleData* d_particles;
    cudaMalloc(&d_particles, particles.size() * sizeof(ParticleData));
    cudaMemcpy(d_particles, particle_data.data(), 
               particles.size() * sizeof(ParticleData), 
               cudaMemcpyHostToDevice);
    
    // Execute CUDA kernels
    unsigned int seed = std::random_device{}();
    cuda_add_random_movement(d_particles, particles.size(), dt, seed);
    cuda_update_positions(d_particles, particles.size(), dt);
    cuda_check_wall_collisions(d_particles, particles.size(), bounds.x, bounds.y);
    
    // Copy results back
    cudaMemcpy(particle_data.data(), d_particles, 
               particles.size() * sizeof(ParticleData), 
               cudaMemcpyDeviceToHost);
    
    // Update particles with results
    for (size_t i = 0; i < particles.size(); ++i) {
        particles[i].position.x = particle_data[i].pos_x;
        particles[i].position.y = particle_data[i].pos_y;
        particles[i].velocity.x = particle_data[i].vel_x;
        particles[i].velocity.y = particle_data[i].vel_y;
        particles[i].collision_counter = particle_data[i].collision_counter;
        particles[i].shape.setPosition(particles[i].position);
        
        // Update color based on collision counter
        if (particles[i].collision_counter > 0) {
            int r = (particles[i].collision_counter * 50) % 256;
            int g = (particles[i].collision_counter * 100) % 256;
            int b = (particles[i].collision_counter * 150) % 256;
            particles[i].color = sf::Color(r, g, b);
        }
    }
    
    // Clean up
    cudaFree(d_particles);
    
    // For now, use CPU for collision detection
    // Full GPU collision detection would require more complex grid implementation
    if (use_grid) {
        build_grid();
        check_particle_collisions_grid();
    } else {
        check_particle_collisions_naive();
    }
#else
    std::cout << "CUDA not available, falling back to serial implementation\n";
    update_serial(dt);
#endif
}

void Simulation::check_wall_collisions(Particle& p) {
    // Left wall
    if (p.position.x - p.radius < 0) {
        p.position.x = p.radius;
        p.velocity.x = std::abs(p.velocity.x);
    }
    // Right wall
    if (p.position.x + p.radius > bounds.x) {
        p.position.x = bounds.x - p.radius;
        p.velocity.x = -std::abs(p.velocity.x);
    }
    // Top wall
    if (p.position.y - p.radius < 0) {
        p.position.y = p.radius;
        p.velocity.y = std::abs(p.velocity.y);
    }
    // Bottom wall
    if (p.position.y + p.radius > bounds.y) {
        p.position.y = bounds.y - p.radius;
        p.velocity.y = -std::abs(p.velocity.y);
    }
}

void Simulation::check_particle_collisions_naive() {
    for (size_t i = 0; i < particles.size(); ++i) {
        for (size_t j = i + 1; j < particles.size(); ++j) {
            handle_collision(particles[i], particles[j]);
        }
    }
}

void Simulation::check_particle_collisions_grid() {
    for (int gy = 0; gy < grid_height; ++gy) {
        for (int gx = 0; gx < grid_width; ++gx) {
            auto& cell = grid[gy][gx];
            
            // Check collisions within cell
            for (size_t i = 0; i < cell.particles.size(); ++i) {
                for (size_t j = i + 1; j < cell.particles.size(); ++j) {
                    handle_collision(*cell.particles[i], *cell.particles[j]);
                }
            }
            
            // Check collisions with right and bottom neighbors only
            // (to avoid double-checking pairs)
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = 0; dx <= 1; ++dx) {
                    if (dx == 0 && dy <= 0) continue;
                    
                    int nx = gx + dx;
                    int ny = gy + dy;
                    
                    if (nx >= 0 && nx < grid_width && ny >= 0 && ny < grid_height) {
                        auto& neighbor = grid[ny][nx];
                        for (auto* p1 : cell.particles) {
                            for (auto* p2 : neighbor.particles) {
                                handle_collision(*p1, *p2);
                            }
                        }
                    }
                }
            }
        }
    }
}

void Simulation::handle_collision(Particle& p1, Particle& p2) {
    sf::Vector2f delta = p2.position - p1.position;
    float dist_sq = delta.x * delta.x + delta.y * delta.y;
    float min_dist = p1.radius + p2.radius;
    float min_dist_sq = min_dist * min_dist;
    
    if (dist_sq < min_dist_sq && dist_sq > 0.0001f) {
        float dist = std::sqrt(dist_sq);
        sf::Vector2f normal = delta / dist;
        
        // Separate particles
        float overlap = min_dist - dist;
        sf::Vector2f separation = normal * (overlap * 0.5f);
        p1.position -= separation;
        p2.position += separation;
        
        // Elastic collision (simplified)
        sf::Vector2f relative_vel = p2.velocity - p1.velocity;
        float vel_along_normal = relative_vel.x * normal.x + relative_vel.y * normal.y;
        
        if (vel_along_normal < 0) {
            float restitution = 0.9f;
            sf::Vector2f impulse = normal * vel_along_normal * restitution;
            
            p1.velocity += impulse;
            p2.velocity -= impulse;
            
            // Change color and increment counter
            p1.changeColor();
            p2.changeColor();
            p1.incrementCollisionCounter();
            p2.incrementCollisionCounter();
        }
    }
}

void Simulation::add_random_movement(Particle& p, float dt) {
    float fx = random_force(rng);
    float fy = random_force(rng);
    
    p.velocity.x += fx * dt;
    p.velocity.y += fy * dt;
    
    // Limit velocity
    float speed_sq = p.velocity.x * p.velocity.x + p.velocity.y * p.velocity.y;
    float max_speed = 300.0f;
    float max_speed_sq = max_speed * max_speed;
    
    if (speed_sq > max_speed_sq) {
        float speed = std::sqrt(speed_sq);
        p.velocity = p.velocity * (max_speed / speed);
    }
}

void Simulation::build_grid() {
    clear_grid();
    
    for (auto& particle : particles) {
        auto [gx, gy] = get_grid_coords(particle.position);
        
        if (gx >= 0 && gx < grid_width && gy >= 0 && gy < grid_height) {
            grid[gy][gx].particles.push_back(&particle);
        }
    }
}

void Simulation::clear_grid() {
    for (auto& row : grid) {
        for (auto& cell : row) {
            cell.particles.clear();
        }
    }
}

int Simulation::get_grid_index(float coord, float cell_size, int grid_dim) {
    int idx = static_cast<int>(coord / cell_size);
    return std::clamp(idx, 0, grid_dim - 1);
}

std::pair<int, int> Simulation::get_grid_coords(const sf::Vector2f& pos) {
    int gx = get_grid_index(pos.x, cell_size, grid_width);
    int gy = get_grid_index(pos.y, cell_size, grid_height);
    return {gx, gy};
}

void Simulation::draw(sf::RenderWindow& window) {
    for (auto& particle : particles) {
        particle.draw(window);
    }
}

