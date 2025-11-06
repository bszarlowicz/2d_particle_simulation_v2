#ifndef SIMULATION_H
#define SIMULATION_H

#include "Particle.h"
#include <vector>
#include <memory>
#include <unordered_map>

enum class SimulationMode {
    SERIAL,
    OPENMP,
    MPI,
    CUDA
};

struct GridCell {
    std::vector<Particle*> particles;
};

class Simulation {
public:
    Simulation(float width, float height, int num_particles, float particle_radius = 5.0f);
    
    void update(float dt, SimulationMode mode = SimulationMode::SERIAL);
    void draw(sf::RenderWindow& window);
    
    int getParticleCount() const { return particles.size(); }

private:
    // Serial implementation
    void update_serial(float dt);
    
    // Parallel implementations
    void update_openmp(float dt);
    void update_mpi(float dt);
    void update_cuda(float dt);
    
    // Helper methods
    void check_wall_collisions(Particle& p);
    void check_particle_collisions_naive();
    void check_particle_collisions_grid();
    void handle_collision(Particle& p1, Particle& p2);
    void add_random_movement(Particle& p, float dt);
    
    // Grid optimization
    void build_grid();
    void clear_grid();
    int get_grid_index(float coord, float cell_size, int grid_dim);
    std::pair<int, int> get_grid_coords(const sf::Vector2f& pos);
    
    std::vector<Particle> particles;
    sf::Vector2f bounds;
    
    // Grid for spatial partitioning
    bool use_grid;
    int grid_width;
    int grid_height;
    float cell_size;
    std::vector<std::vector<GridCell>> grid;
    
    // Random number generation
    std::mt19937 rng;
    std::uniform_real_distribution<float> random_force;
};

#endif // SIMULATION_H

