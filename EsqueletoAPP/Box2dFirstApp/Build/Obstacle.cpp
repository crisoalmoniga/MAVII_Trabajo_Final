#include "Obstacle.h"
#include "Assets.h"
#include "../Src/Box2DHelper.h"

Obstacle::Obstacle(b2World* world, const b2Vec2& position, const b2Vec2& sz, Type blockType)
    : Collidable(Kind::Obstacle), physicsWorld(world), size(sz), type(blockType), hit(false) {

    switch (type) {
    case Type::STONE:
        // Body estatico: no responde a fuerzas ni a golpes. Friccion alta
        // para que los ladrillos apoyados no resbalen.
        body = Box2DHelper::CreateRectangularStaticBody(world, size.x, size.y);
        body->GetFixtureList()->SetFriction(0.8f);
        break;

    case Type::STEEL:
        // Body dinamico con densidad 4.0 (los ladrillos usan 1.0), por lo
        // que pesa cuatro veces mas que un ladrillo de igual tamano.
        body = Box2DHelper::CreateRectangularDynamicBody(world, size.x, size.y, 4.0f, 0.4f, 0.1f);
        break;

    default:
        // Ladrillo: body dinamico con densidad 1.0, friccion 0.4 y
        // restitucion 0.1 (rebote bajo para que la pared sea estable).
        body = Box2DHelper::CreateRectangularDynamicBody(world, size.x, size.y, 1.0f, 0.4f, 0.1f);
        break;
    }

    // El helper crea el body en (0,0), por lo que luego se lo reubica.
    body->SetTransform(position, 0.0f);

    // Asocia el body con este objeto para poder identificarlo como
    // obstaculo en CollisionManager::BeginContact.
    body->GetUserData().pointer = reinterpret_cast<uintptr_t>(static_cast<Collidable*>(this));
}

Obstacle::~Obstacle() {
    // Al destruir el body, Box2D elimina tambien los joints que lo usan.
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

    sf::Vector2f center(pos.x * SCALE, pos.y * SCALE);
    sf::Vector2f sizePx(size.x * SCALE, size.y * SCALE);
    // Box2D trabaja los angulos en radianes; SFML espera grados.
    float angleDeg = angle * 180.0f / b2_pi;

    // Cada tipo de bloque usa su sprite, ubicado y rotado como el body.
    switch (type) {
    case Type::STONE:
        // La piedra se dibuja como mosaico para no deformar la textura en
        // los bloques altos y angostos.
        Assets::drawCentered(window, Assets::STONE, center, angleDeg, sizePx, true);
        break;
    case Type::STEEL:
        // Se elige el sprite segun la proporcion del bloque.
        Assets::drawCentered(window, size.x > size.y * 1.2f ? Assets::STEEL_WIDE : Assets::STEEL_SQUARE,
                             center, angleDeg, sizePx);
        break;
    default:
        // El ladrillo golpeado cambia a un sprite con grietas.
        Assets::drawCentered(window, hit ? Assets::BRICK_HIT : Assets::BRICK, center, angleDeg, sizePx);
        break;
    }
}

void Obstacle::markHit() {
    hit = true;
}
