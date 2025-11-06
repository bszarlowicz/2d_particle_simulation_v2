#include <SFML/Graphics.hpp>
#include "src/Simulation.h"
#include <string>
#include <optional>
#include <iostream>

#ifdef HAVE_MPI
#include <mpi.h>
#endif

static SimulationMode parseMode(const std::string& s) {
    if (s == "serial") return SimulationMode::SERIAL;
    if (s == "openmp") return SimulationMode::OPENMP;
    if (s == "mpi")    return SimulationMode::MPI;
    if (s == "cuda")   return SimulationMode::CUDA;
    return SimulationMode::SERIAL;
}

int main(int argc, char** argv) {
    const unsigned int WINDOW_WIDTH  = 1200;
    const unsigned int WINDOW_HEIGHT = 800;
    const float        SIM_WIDTH     = static_cast<float>(WINDOW_WIDTH);
    const float        SIM_HEIGHT    = static_cast<float>(WINDOW_HEIGHT);
    const int          NUM_PARTICLES = 500;
    const float        RADIUS        = 5.f;

    SimulationMode mode = (argc >= 2) ? parseMode(argv[1]) : SimulationMode::SERIAL;

    sf::VideoMode videoMode(sf::Vector2u(WINDOW_WIDTH, WINDOW_HEIGHT), 32);
    sf::RenderWindow window(videoMode, "Particle Simulation 2D");
    window.setFramerateLimit(60);

#ifdef HAVE_MPI
    int mpiInitFlag = 0;
    MPI_Initialized(&mpiInitFlag);
    auto ensureMpiInit = [&]() {
        int inited = 0;
        MPI_Initialized(&inited);
        if (!inited) {
            int provided = 0;
            MPI_Init(nullptr, nullptr);
            MPI_Query_thread(&provided);
            std::cout << "[MPI] Initialized (thread level=" << provided << ")\n";
        }
    };
    if (mode == SimulationMode::MPI) {
        ensureMpiInit();
    }
#else
    auto ensureMpiInit = []() {
        std::cerr << "[MPI] Not built with MPI (HAVE_MPI=OFF). Ignoring MPI mode.\n";
    };
#endif

    Simulation sim(SIM_WIDTH, SIM_HEIGHT, NUM_PARTICLES, RADIUS);

    sf::Clock clock;
    while (window.isOpen()) {
        while (auto ev = window.pollEvent()) {
            if (ev->is<sf::Event::Closed>()) {
                window.close();
                break;
            }
            if (auto* key = ev->getIf<sf::Event::KeyPressed>()) {
                switch (key->code) {
                    case sf::Keyboard::Key::Num1: mode = SimulationMode::SERIAL; break;
                    case sf::Keyboard::Key::Num2: mode = SimulationMode::OPENMP; break;
                    case sf::Keyboard::Key::Num3:
                        ensureMpiInit();
#ifdef HAVE_MPI
                        mode = SimulationMode::MPI;
#else
                        mode = SimulationMode::SERIAL;
#endif
                        break;
                    case sf::Keyboard::Key::Num4: mode = SimulationMode::CUDA;   break;
                    default: break;
                }
            }
        }

        float dt = clock.restart().asSeconds();

        sim.update(dt, mode);
        window.clear(sf::Color::Black);
        sim.draw(window);
        window.display();
    }

#ifdef HAVE_MPI
    int finalized = 0, initialized = 0;
    MPI_Finalized(&finalized);
    MPI_Initialized(&initialized);
    if (initialized && !finalized) {
        MPI_Finalize();
        std::cout << "[MPI] Finalized\n";
    }
#endif

    return 0;
}