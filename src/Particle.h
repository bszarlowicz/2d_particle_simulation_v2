#ifndef PARTICLE_H
#define PARTICLE_H

#include <SFML/Graphics.hpp>
#include <random>

class Particle {
public:
    sf::Vector2f position;
    sf::Vector2f velocity;
    float radius;
    sf::Color color;
    int collision_counter;
    sf::CircleShape shape;

    Particle(float x, float y, float vx, float vy, float r)
        : position(x, y)
        , velocity(vx, vy)
        , radius(r)
        , color(sf::Color::White)
        , collision_counter(0)
        , shape(r)
    {
        shape.setPosition(position);
        shape.setFillColor(color);
        shape.setOrigin(sf::Vector2f(radius, radius));
    }

    void update(float dt) {
        position += velocity * dt;
        shape.setPosition(position);
    }

    void draw(sf::RenderWindow& window) {
        shape.setFillColor(color);
        window.draw(shape);
    }

    void changeColor() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_int_distribution<> dis(0, 255);
        
        color = sf::Color(dis(gen), dis(gen), dis(gen));
    }

    void incrementCollisionCounter() {
        collision_counter++;
    }
};

#endif // PARTICLE_H

