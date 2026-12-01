#include "Ragdoll.h"
#include "../Src/Box2DHelper.h"

namespace {
    // Los fixtures con el mismo groupIndex negativo nunca colisionan entre
    // si. Se usa para que las partes del ragdoll no choquen unas con otras.
    constexpr int16 kRagdollGroup = -1;
}

void Ragdoll::tag(b2Body* body) {
    // Todas las partes apuntan al mismo Ragdoll, de modo que cualquier
    // contacto se atribuye al ragdoll completo.
    body->GetUserData().pointer = reinterpret_cast<uintptr_t>(static_cast<Collidable*>(this));
}

b2Body* Ragdoll::createLimb(b2World* world, const b2Vec2& center, float w, float h, float density) {
    // Body rectangular dinamico, reubicado en la posicion de la extremidad.
    b2Body* body = Box2DHelper::CreateRectangularDynamicBody(world, w, h, density, 0.3f, 0.1f);
    body->SetTransform(center, 0.0f);

    // Filtro de colision: evita que la extremidad choque con el resto del
    // ragdoll, lo que provocaria vibraciones constantes.
    b2Fixture* fixture = body->GetFixtureList();
    b2Filter filter = fixture->GetFilterData();
    filter.groupIndex = kRagdollGroup;
    fixture->SetFilterData(filter);

    tag(body);
    return body;
}

Ragdoll::Ragdoll(b2World* world, const b2Vec2& position)
    : Collidable(Kind::Ragdoll), physicsWorld(world) {

    // El torso es la referencia: el resto de las partes se ubica en
    // posiciones relativas a el.
    torso = createLimb(world, position, TORSO_W, TORSO_H, 1.0f);

    // La cabeza es circular, por lo que no usa createLimb, pero recibe el
    // mismo filtro de colision y el mismo tag.
    head = Box2DHelper::CreateCircularDynamicBody(world, HEAD_RADIUS, 0.8f, 0.3f, 0.1f);
    head->SetTransform(position + b2Vec2(0.0f, -(TORSO_H / 2.0f + HEAD_RADIUS)), 0.0f);
    b2Fixture* headFixture = head->GetFixtureList();
    b2Filter headFilter = headFixture->GetFilterData();
    headFilter.groupIndex = kRagdollGroup;
    headFixture->SetFilterData(headFilter);
    tag(head);

    // Brazos a los costados del torso y piernas debajo. La densidad (0.8)
    // es menor que la del torso (1.0), por lo que son mas livianos.
    leftArm = createLimb(world, position + b2Vec2(-(TORSO_W / 2.0f + LIMB_W / 2.0f), -TORSO_H / 4.0f), LIMB_W, LIMB_H, 0.8f);
    rightArm = createLimb(world, position + b2Vec2((TORSO_W / 2.0f + LIMB_W / 2.0f), -TORSO_H / 4.0f), LIMB_W, LIMB_H, 0.8f);
    leftLeg = createLimb(world, position + b2Vec2(-TORSO_W / 4.0f, TORSO_H / 2.0f + LIMB_H / 2.0f), LIMB_W, LIMB_H, 0.8f);
    rightLeg = createLimb(world, position + b2Vec2(TORSO_W / 4.0f, TORSO_H / 2.0f + LIMB_H / 2.0f), LIMB_W, LIMB_H, 0.8f);

    // Un revolute joint une dos bodies en un punto de anclaje y les permite
    // rotar alrededor de el. Con enableLimit y los angulos lowerAngle y
    // upperAngle se acota el rango de giro de cada articulacion.
    auto joinAt = [&](b2Body* a, b2Body* b, const b2Vec2& anchor) {
        b2RevoluteJointDef jointDef;
        jointDef.Initialize(a, b, anchor);
        jointDef.enableLimit = true;
        jointDef.lowerAngle = -0.4f * b2_pi;
        jointDef.upperAngle = 0.4f * b2_pi;
        world->CreateJoint(&jointDef);
    };

    // Articulaciones: cuello, hombros y caderas.
    joinAt(torso, head, position + b2Vec2(0.0f, -TORSO_H / 2.0f));
    joinAt(torso, leftArm, position + b2Vec2(-TORSO_W / 2.0f, -TORSO_H / 4.0f));
    joinAt(torso, rightArm, position + b2Vec2(TORSO_W / 2.0f, -TORSO_H / 4.0f));
    joinAt(torso, leftLeg, position + b2Vec2(-TORSO_W / 4.0f, TORSO_H / 2.0f));
    joinAt(torso, rightLeg, position + b2Vec2(TORSO_W / 4.0f, TORSO_H / 2.0f));
}

Ragdoll::~Ragdoll() {
    // Al destruir un body, Box2D elimina tambien los joints que lo usan.
    physicsWorld->DestroyBody(torso);
    physicsWorld->DestroyBody(head);
    physicsWorld->DestroyBody(leftArm);
    physicsWorld->DestroyBody(rightArm);
    physicsWorld->DestroyBody(leftLeg);
    physicsWorld->DestroyBody(rightLeg);
}

void Ragdoll::update() {
    // El movimiento lo resuelve Box2D; no hay logica adicional por ahora.
}

void Ragdoll::draw(sf::RenderWindow& window) {
    // Dibuja un rectangulo con la posicion y el angulo del body recibido.
    auto drawBox = [&](b2Body* body, float w, float h, sf::Color color) {
        const b2Vec2& pos = body->GetPosition();
        float angle = body->GetAngle();

        sf::RectangleShape shape(sf::Vector2f(w * SCALE, h * SCALE));
        shape.setOrigin(w * SCALE / 2.0f, h * SCALE / 2.0f);
        shape.setPosition(pos.x * SCALE, pos.y * SCALE);
        shape.setRotation(angle * 180.0f / b2_pi);
        shape.setFillColor(color);
        shape.setOutlineColor(sf::Color::Black);
        shape.setOutlineThickness(1.0f);
        window.draw(shape);
    };

    drawBox(torso, TORSO_W, TORSO_H, sf::Color(70, 130, 200));
    drawBox(leftArm, LIMB_W, LIMB_H, sf::Color(70, 130, 200));
    drawBox(rightArm, LIMB_W, LIMB_H, sf::Color(70, 130, 200));
    drawBox(leftLeg, LIMB_W, LIMB_H, sf::Color(50, 90, 150));
    drawBox(rightLeg, LIMB_W, LIMB_H, sf::Color(50, 90, 150));

    // La cabeza se dibuja como circulo.
    const b2Vec2& headPos = head->GetPosition();
    sf::CircleShape headShape(HEAD_RADIUS * SCALE);
    headShape.setOrigin(HEAD_RADIUS * SCALE, HEAD_RADIUS * SCALE);
    headShape.setPosition(headPos.x * SCALE, headPos.y * SCALE);
    headShape.setFillColor(sf::Color(240, 200, 160));
    headShape.setOutlineColor(sf::Color::Black);
    headShape.setOutlineThickness(1.0f);
    window.draw(headShape);
}

void Ragdoll::launch(const b2Vec2& impulse) {
    // El impulso se aplica solo al torso y a la cabeza (esta ultima con
    // menor intensidad). Brazos y piernas son arrastrados por los joints.
    torso->ApplyLinearImpulseToCenter(impulse, true);
    head->ApplyLinearImpulseToCenter(0.6f * impulse, true);
}

b2Vec2 Ragdoll::getPosition() const {
    return torso->GetPosition();
}

bool Ragdoll::isAtRest(float speedThreshold) const {
    // Un body dormido esta en reposo. Si sigue despierto, se considera en
    // reposo cuando su velocidad lineal es menor al umbral.
    if (!torso->IsAwake())
        return true;
    return torso->GetLinearVelocity().Length() < speedThreshold;
}
