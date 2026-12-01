#pragma once
#include <SFML/Graphics.hpp>
#include <box2d/box2d.h>
#include "CollisionManager.h"

// Muneco articulado formado por varios cuerpos rigidos (torso, cabeza,
// brazos y piernas) unidos al torso mediante revolute joints. Cada parte se
// simula como un body independiente, y los joints restringen su movimiento
// relativo alrededor de un punto de anclaje.
class Ragdoll : public Collidable {
public:
    Ragdoll(b2World* world, const b2Vec2& position);
    // Destruye los bodies del ragdoll en el mundo de Box2D (los joints se
    // eliminan junto con ellos). Sin esto los bodies quedarian en el mundo
    // apuntando a un objeto ya liberado.
    ~Ragdoll();

    // Sin logica propia: cada parte se actualiza dentro de world->Step().
    void update();

    // Dibuja cada parte (rectangulos para torso, brazos y piernas; circulo
    // para la cabeza) segun la posicion y el angulo de su body.
    void draw(sf::RenderWindow& window);

    // Dispara el ragdoll aplicando un impulso lineal al torso y, en menor
    // medida, a la cabeza. Un impulso modifica la cantidad de movimiento de
    // forma instantanea (p = m * v).
    void launch(const b2Vec2& impulse);

    b2Vec2 getPosition() const;

    // Indica si el ragdoll termino de moverse: el torso esta dormido (Box2D
    // duerme los bodies en reposo) o su velocidad es menor al umbral dado.
    bool isAtRest(float speedThreshold) const;

private:
    // Crea una extremidad rectangular dinamica en la posicion indicada, con
    // el filtro de colision que evita choques entre partes del mismo ragdoll.
    b2Body* createLimb(b2World* world, const b2Vec2& center, float w, float h, float density);
    // Asocia el body con este Ragdoll mediante el user data, para
    // identificarlo en los contactos (igual que en Obstacle).
    void tag(b2Body* body);

    b2World* physicsWorld;

    b2Body* torso;
    b2Body* head;
    b2Body* leftArm;
    b2Body* rightArm;
    b2Body* leftLeg;
    b2Body* rightLeg;

    static constexpr float SCALE = 30.0f;
    static constexpr float HEAD_RADIUS = 0.25f;
    static constexpr float TORSO_W = 0.5f;
    static constexpr float TORSO_H = 0.9f;
    static constexpr float LIMB_W = 0.22f;
    static constexpr float LIMB_H = 0.6f;
};
