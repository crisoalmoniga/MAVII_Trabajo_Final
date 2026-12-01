#include "Obstacle.h"
#include "../Src/Box2DHelper.h"

Obstacle::Obstacle(b2World* world, const b2Vec2& position, const b2Vec2& sz)
    : Collidable(Kind::Obstacle), physicsWorld(world), size(sz), hit(false) {

    // Body dinamico rectangular con densidad 1.0, friccion 0.4 y
    // restitucion 0.1 (rebote bajo para que la pared sea estable). El
    // helper crea el body en (0,0), por lo que luego se lo reubica.
    body = Box2DHelper::CreateRectangularDynamicBody(world, size.x, size.y, 1.0f, 0.4f, 0.1f);
    body->SetTransform(position, 0.0f);

    // Asocia el body con este objeto para poder identificarlo como
    // obstaculo en CollisionManager::BeginContact.
    body->GetUserData().pointer = reinterpret_cast<uintptr_t>(static_cast<Collidable*>(this));
}

Obstacle::~Obstacle() {
    physicsWorld->DestroyBody(body);
}

void Obstacle::update() {
    // El movimiento del obstaculo lo resuelve Box2D; no hay logica adicional.
}

void Obstacle::draw(sf::RenderWindow& window) {
    // Posicion y angulo del body tras el ultimo world->Step(). La posicion
    // se pasa de metros a pixeles multiplicando por SCALE.
    const b2Vec2& pos = body->GetPosition();
    float angle = body->GetAngle();

    sf::RectangleShape shape(sf::Vector2f(size.x * SCALE, size.y * SCALE));
    shape.setOrigin(size.x * SCALE / 2.0f, size.y * SCALE / 2.0f);
    shape.setPosition(pos.x * SCALE, pos.y * SCALE);
    // Box2D trabaja los angulos en radianes; SFML espera grados.
    shape.setRotation(angle * 180.0f / b2_pi);
    // Color rojizo si el ladrillo ya fue golpeado, marron en caso contrario.
    shape.setFillColor(hit ? sf::Color(200, 80, 80) : sf::Color(139, 94, 60));
    shape.setOutlineColor(sf::Color::Black);
    shape.setOutlineThickness(1.0f);

    window.draw(shape);
}

void Obstacle::markHit() {
    hit = true;
}
