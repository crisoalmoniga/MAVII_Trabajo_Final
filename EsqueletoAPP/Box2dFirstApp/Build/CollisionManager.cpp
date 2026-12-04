#include "CollisionManager.h"
#include "Obstacle.h"
#include "Audio.h"

CollisionManager::CollisionManager() : hits(0) {}

void CollisionManager::BeginContact(b2Contact* contact) {
    // Recupera el Collidable asociado al body de cada fixture del contacto
    // (asignado con GetUserData().pointer en Ragdoll y Obstacle).
    auto* collidableA = reinterpret_cast<Collidable*>(contact->GetFixtureA()->GetBody()->GetUserData().pointer);
    auto* collidableB = reinterpret_cast<Collidable*>(contact->GetFixtureB()->GetBody()->GetUserData().pointer);

    // El piso y las paredes limite no tienen Collidable (puntero nulo),
    // por lo que sus contactos se ignoran.
    if (!collidableA || !collidableB)
        return;

    // Busca el caso ragdoll contra obstaculo. Los fixtures A y B pueden
    // llegar en cualquier orden, por eso se evaluan ambas combinaciones.
    Collidable* obstacleSide = nullptr;
    if (collidableA->kind == Collidable::Kind::Ragdoll && collidableB->kind == Collidable::Kind::Obstacle)
        obstacleSide = collidableB;
    else if (collidableB->kind == Collidable::Kind::Ragdoll && collidableA->kind == Collidable::Kind::Obstacle)
        obstacleSide = collidableA;

    if (!obstacleSide)
        return;
    Obstacle* obstacle = static_cast<Obstacle*>(obstacleSide);

    // Los bloques de piedra y de acero no suman puntos; solo los ladrillos.
    if (!obstacle->scores())
        return;

    // Cada ladrillo se cuenta una sola vez, aunque siga en contacto
    // durante varios frames.
    if (!obstacle->isHit()) {
        obstacle->markHit();
        ++hits;
        Audio::play(Audio::BRICK_HIT);
    }
}

void CollisionManager::handleCollisions() {
    // Los contactos se resuelven automaticamente via BeginContact durante
    // world->Step(). Se deja disponible por si se necesita logica extra por frame.
}
