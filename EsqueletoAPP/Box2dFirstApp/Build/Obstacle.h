#pragma once
#include <SFML/Graphics.hpp>
#include <box2d/box2d.h>
#include "CollisionManager.h"

// Ladrillo de la pared. Es un cuerpo dinamico de Box2D: la simulacion de
// su movimiento la resuelve el motor, y esta clase solo crea el body y lo
// dibuja segun su posicion actual.
class Obstacle : public Collidable {
public:
    Obstacle(b2World* world, const b2Vec2& position, const b2Vec2& size);
    // Destruye el body del ladrillo en el mundo de Box2D.
    ~Obstacle();

    // Sin logica propia: el movimiento lo resuelve world->Step().
    void update();

    // Dibuja el ladrillo como un rectangulo, convirtiendo la posicion y el
    // angulo del body (metros y radianes) a pixeles y grados. Cambia de
    // color una vez que fue golpeado.
    void draw(sf::RenderWindow& window);

    // Lo invoca CollisionManager cuando el ragdoll lo toca por primera vez.
    void markHit();
    bool isHit() const { return hit; }

private:
    b2World* physicsWorld;
    b2Body* body;
    b2Vec2 size;
    bool hit;

    // Pixeles por metro (misma escala que Ragdoll y Level).
    static constexpr float SCALE = 30.0f;
};
