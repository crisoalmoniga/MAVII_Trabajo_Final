#pragma once
#include <SFML/Graphics.hpp>
#include <box2d/box2d.h>
#include "CollisionManager.h"

// Bloque del escenario. Segun su tipo es un cuerpo dinamico o estatico de
// Box2D: la simulacion del movimiento la resuelve el motor, y esta clase
// solo crea el body y lo dibuja segun su posicion actual.
class Obstacle : public Collidable {
public:
    // Tipos de bloque:
    //  BRICK  ladrillo dinamico; se derriba para sumar puntos.
    //  STONE  bloque de piedra estatico; no se mueve al ser golpeado.
    //  STEEL  bloque de acero dinamico y pesado; no suma puntos. Se usa
    //         colgado de un distance joint (pendulo) o sobre un riel
    //         (prismatic joint).
    enum class Type { BRICK, STONE, STEEL };

    Obstacle(b2World* world, const b2Vec2& position, const b2Vec2& size, Type type = Type::BRICK);
    // Destruye el body del bloque en el mundo de Box2D.
    ~Obstacle();

    // Sin logica propia: el movimiento lo resuelve world->Step().
    void update();

    // Dibuja el sprite del bloque, convirtiendo la posicion y el angulo
    // del body (metros y radianes) a pixeles y grados. Los ladrillos
    // cambian de sprite (con grietas) una vez que fueron golpeados.
    void draw(sf::RenderWindow& window);

    // Lo invoca CollisionManager cuando el ragdoll lo toca por primera vez.
    void markHit();
    bool isHit() const { return hit; }

    // Solo los ladrillos suman puntos y cuentan para completar el nivel.
    bool scores() const { return type == Type::BRICK; }
    Type getType() const { return type; }

    // Body de Box2D, necesario para unirlo con joints desde Level.
    b2Body* getBody() const { return body; }

private:
    b2World* physicsWorld;
    b2Body* body;
    b2Vec2 size;
    Type type;
    bool hit;

    // Pixeles por metro (misma escala que Ragdoll y Level).
    static constexpr float SCALE = 30.0f;
};
