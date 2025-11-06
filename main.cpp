#include <SFML/Graphics.hpp>
#include <iostream>
#include <sstream>
#include <iomanip>
#include "src/Simulation.h"

#ifdef HAVE_MPI
#include <mpi.h>
#endif

int main(int argc, char* argv[]) {
#ifdef HAVE_MPI
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
#else
    int rank = 0;
    int size = 1;
#endif
    // Configuration
    const float WINDOW_WIDTH = 1200.0f;
    const float WINDOW_HEIGHT = 800.0f;
    const int NUM_PARTICLES = 500;
    const float PARTICLE_RADIUS = 5.0f;
    
    // Parse command line arguments
    SimulationMode mode = SimulationMode::SERIAL;
    if (argc > 1) {
        std::string mode_arg = argv[1];
        if (mode_arg == "openmp" || mode_arg == "omp") {
            mode = SimulationMode::OPENMP;
            if (rank == 0) std::cout << "Using OpenMP mode\n";
        } else if (mode_arg == "mpi") {
            mode = SimulationMode::MPI;
            if (rank == 0) std::cout << "Using MPI mode with " << size << " processes\n";
        } else if (mode_arg == "cuda") {
            mode = SimulationMode::CUDA;
            if (rank == 0) std::cout << "Using CUDA mode\n";
        } else if (mode_arg == "serial") {
            mode = SimulationMode::SERIAL;
            if (rank == 0) std::cout << "Using Serial mode\n";
        } else {
            if (rank == 0) {
                std::cout << "Unknown mode: " << mode_arg << "\n";
                std::cout << "Available modes: serial, openmp/omp, mpi, cuda\n";
                std::cout << "Using Serial mode as default\n";
            }
        }
    } else {
        if (rank == 0) {
            std::cout << "Usage: " << argv[0] << " [mode]\n";
            std::cout << "Available modes: serial, openmp/omp, mpi, cuda\n";
            std::cout << "Using Serial mode as default\n";
        }
    }
    
    // For MPI mode, only rank 0 creates the window and handles visualization
    if (mode == SimulationMode::MPI && rank != 0) {
        // Create simulation without window
        Simulation simulation(WINDOW_WIDTH, WINDOW_HEIGHT, NUM_PARTICLES / size, PARTICLE_RADIUS);
        
        // Run simulation loop without visualization
        while (true) {
            // Just update, no rendering
            simulation.update(0.016f, mode); // ~60 FPS
            
            // In a real implementation, this would need synchronization
            // and a proper exit condition
        }
        
#ifdef HAVE_MPI
        MPI_Finalize();
#endif
        return 0;
    }
    
    // Create window
    sf::RenderWindow window(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), 
                           "Particle Simulation 2D");
    window.setFramerateLimit(60);
    
    // Create simulation
    Simulation simulation(WINDOW_WIDTH, WINDOW_HEIGHT, NUM_PARTICLES, PARTICLE_RADIUS);
    
    // Create clock for deltaTime and FPS
    sf::Clock clock;
    sf::Clock fps_clock;
    int frame_count = 0;
    float fps = 0.0f;
    
    // Main loop
    while (window.isOpen()) {
        // Handle events
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }
            
            // Toggle modes with keys
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Num1) {
                    mode = SimulationMode::SERIAL;
                    std::cout << "Switched to Serial mode\n";
                } else if (event.key.code == sf::Keyboard::Num2) {
                    mode = SimulationMode::OPENMP;
                    std::cout << "Switched to OpenMP mode\n";
                } else if (event.key.code == sf::Keyboard::Num3) {
                    mode = SimulationMode::MPI;
                    std::cout << "Switched to MPI mode\n";
                } else if (event.key.code == sf::Keyboard::Num4) {
                    mode = SimulationMode::CUDA;
                    std::cout << "Switched to CUDA mode\n";
                }
            }
        }
        
        // Get deltaTime
        float dt = clock.restart().asSeconds();
        
        // Update simulation
        simulation.update(dt, mode);
        
        // Calculate FPS
        frame_count++;
        if (fps_clock.getElapsedTime().asSeconds() >= 1.0f) {
            fps = frame_count / fps_clock.restart().asSeconds();
            frame_count = 0;
        }
        
        // Update window title with FPS and mode
        std::ostringstream title;
        title << "Particle Simulation 2D - ";
        switch(mode) {
            case SimulationMode::SERIAL: title << "Serial"; break;
            case SimulationMode::OPENMP: title << "OpenMP"; break;
            case SimulationMode::MPI: title << "MPI"; break;
            case SimulationMode::CUDA: title << "CUDA"; break;
        }
        title << " - FPS: " << std::fixed << std::setprecision(1) << fps
              << " - Particles: " << simulation.getParticleCount();
        window.setTitle(title.str());
        
        // Render
        window.clear(sf::Color::Black);
        simulation.draw(window);
        window.display();
    }
    
#ifdef HAVE_MPI
    MPI_Finalize();
#endif
    
    return 0;
}

