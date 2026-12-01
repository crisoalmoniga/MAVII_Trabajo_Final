#pragma once
#include <SFML/Graphics.hpp>
#include <box2d/box2d.h>

// Base comun para los objetos fisicos que deben poder identificarse dentro
// de un contacto de Box2D. Cada body guarda un puntero a su Collidable en el
// user data (b2Body::GetUserData), y "kind" indica el tipo real para poder
// hacer el cast correspondiente.
class Collidable {
public:
    enum class Kind { Ragdoll, Obstacle };

    explicit Collidable(Kind kind) : kind(kind) {}
    virtual ~Collidable() = default;

    Kind kind;
};

// Listener de contactos del mundo de Box2D. Hereda de b2ContactListener y
// redefine BeginContact, que Box2D invoca cuando dos fixtures empiezan a
// tocarse durante world->Step().
class CollisionManager : public b2ContactListener {
public:
    CollisionManager();

    // Detecta los contactos entre el ragdoll y un obstaculo. Cada obstaculo
    // se marca como golpeado la primera vez que es tocado y se incrementa
    // el contador de hits.
    void BeginContact(b2Contact* contact) override;

    // Punto de extension para logica de colision adicional por frame.
    // Actualmente no se usa, ya que BeginContact cubre lo necesario.
    void handleCollisions();

    // Cantidad de obstaculos distintos tocados por el ragdoll en el nivel.
    // Se usa para calcular el puntaje y para determinar si el nivel esta completo.
    int getHits() const { return hits; }

private:
    int hits;
};
