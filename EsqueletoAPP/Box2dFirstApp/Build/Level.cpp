#include "Level.h"
#include "Audio.h"
#include "Assets.h"
#include "../Src/Box2DHelper.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
    // Grosor de las paredes y el techo que delimitan el area jugable.
    constexpr float kWallThickness = 0.4f;
    // Velocidad por debajo de la cual el ragdoll se considera detenido.
    constexpr float kRestSpeed = 0.5f;
    // Friccion del piso y de los limites. Un valor alto evita que la pared
    // de ladrillos se deslice al iniciar el nivel.
    constexpr float kStaticFriction = 0.8f;
    // Pixeles por metro.
    constexpr float kScale = 30.0f;

    // Dibuja un segmento de recta con grosor entre dos puntos en metros.
    // Se usa un rectangulo rotado porque las lineas de SFML tienen 1 pixel.
    void drawSegment(sf::RenderWindow& window, const b2Vec2& a, const b2Vec2& b, float thickness, sf::Color color) {
        float dx = (b.x - a.x) * kScale;
        float dy = (b.y - a.y) * kScale;
        float length = std::sqrt(dx * dx + dy * dy);
        sf::RectangleShape line(sf::Vector2f(length, thickness));
        line.setOrigin(0.0f, thickness / 2.0f);
        line.setPosition(a.x * kScale, a.y * kScale);
        line.setRotation(std::atan2(dy, dx) * 180.0f / b2_pi);
        line.setFillColor(color);
        window.draw(line);
    }
}

Level::Level(Counter* counter, int levelNumber, int requiredScore)
    // Mundo de Box2D con gravedad (0, 9.8). El eje y crece hacia abajo en
    // pantalla, por lo que la gravedad es positiva en y.
    : world(b2Vec2(0.0f, 9.8f)),
      brickCount(0),
      ceilingBody(nullptr),
      ragdoll(nullptr),
      counter(counter),
      livesRemaining(MAX_LIVES),
      failed(false),
      levelNumber(levelNumber),
      requiredScore(requiredScore),
      aimAngleDeg(35.0f),
      power(6.0f),
      launched(false),
      fireLocked(true),
      fontLoaded(false) {
}

Level::~Level() {
    // Libera los objetos creados con new. Los bodies de Box2D los destruye
    // el b2World al destruirse como miembro de esta clase.
    delete ragdoll;
    for (Obstacle* obstacle : obstacles)
        delete obstacle;
}

void Level::spawnObstacle(float x, float y, float w, float h) {
    obstacles.push_back(new Obstacle(&world, b2Vec2(x, y), b2Vec2(w, h), Obstacle::Type::BRICK));
    ++brickCount;
}

void Level::spawnStone(float x, float y, float w, float h) {
    obstacles.push_back(new Obstacle(&world, b2Vec2(x, y), b2Vec2(w, h), Obstacle::Type::STONE));
}

void Level::spawnStoneOnGround(float x, float w, float h) {
    // El centro queda media altura por encima de la superficie del piso.
    spawnStone(x, GROUND_Y - GROUND_HALF_HEIGHT - h / 2.0f, w, h);
}

void Level::spawnPendulum(float anchorX, float bobCenterY, float w, float h, float startOffsetX) {
    // Largo de la cuerda: desde la cara inferior del techo hasta la parte
    // superior del bloque en su posicion de reposo.
    b2Vec2 anchorCeiling(anchorX, kWallThickness);
    float ropeLength = bobCenterY - h / 2.0f - kWallThickness;

    // El bloque arranca con la cuerda tensa pero inclinada: su punto de
    // anclaje se corre startOffsetX en horizontal y sube lo necesario para
    // conservar el largo de la cuerda (Pitagoras).
    b2Vec2 anchorBob(anchorX + startOffsetX,
                     kWallThickness + std::sqrt(ropeLength * ropeLength - startOffsetX * startOffsetX));
    Obstacle* bob = new Obstacle(&world, b2Vec2(anchorBob.x, anchorBob.y + h / 2.0f), b2Vec2(w, h),
                                 Obstacle::Type::STEEL);
    obstacles.push_back(bob);
    // Poco amortiguamiento de giro para que el bloque no rote sin control;
    // sin amortiguamiento lineal, la oscilacion se mantiene.
    bob->getBody()->SetAngularDamping(1.0f);

    // Un distance joint mantiene constante la distancia entre dos puntos de
    // anclaje: uno en la cara inferior del techo (body estatico) y otro en
    // la parte superior del bloque. Al arrancar desplazado, la gravedad lo
    // hace oscilar como un pendulo sin necesidad de un golpe.

    b2DistanceJointDef jointDef;
    jointDef.Initialize(ceilingBody, bob->getBody(), anchorCeiling, anchorBob);
    // Con minLength == maxLength la cuerda es inextensible (rigida). Con
    // el rango por defecto (0 a infinito) no limitaria nada.
    jointDef.minLength = jointDef.length;
    jointDef.maxLength = jointDef.length;
    ropes.push_back(static_cast<b2DistanceJoint*>(world.CreateJoint(&jointDef)));
}

void Level::spawnRam(float startX, float y, float travel, float w, float h) {
    // Bloque de acero en el extremo izquierdo del riel.
    Obstacle* ram = new Obstacle(&world, b2Vec2(startX, y), b2Vec2(w, h), Obstacle::Type::STEEL);
    obstacles.push_back(ram);

    // El riel es un body estatico sin fixtures, usado solo como referencia
    // del joint.
    b2Body* rail = Box2DHelper::CreateStaticBody(&world);
    rail->SetTransform(b2Vec2(startX, y), 0.0f);

    // Un prismatic joint permite el movimiento solo a lo largo de un eje
    // (aqui el horizontal) e impide rotar y desplazarse en otras
    // direcciones. Los limites acotan el recorrido entre 0 y travel metros.
    b2PrismaticJointDef jointDef;
    jointDef.Initialize(rail, ram->getBody(), b2Vec2(startX, y), b2Vec2(1.0f, 0.0f));
    jointDef.enableLimit = true;
    jointDef.lowerTranslation = 0.0f;
    jointDef.upperTranslation = travel;
    // Motor con velocidad objetivo 0 y fuerza maxima baja: funciona como un
    // freno por friccion que detiene el ariete tras el golpe.
    jointDef.enableMotor = true;
    jointDef.motorSpeed = 0.0f;
    jointDef.maxMotorForce = 2.0f;
    world.CreateJoint(&jointDef);

    rails.push_back({ b2Vec2(startX, y), b2Vec2(startX + travel, y) });
}

float Level::spawnWall(float baseX, int cols, int rows, float brickW, float brickH) {
    // Pared apoyada en la superficie del piso.
    return spawnWallOn(baseX, cols, rows, GROUND_Y - GROUND_HALF_HEIGHT, brickW, brickH);
}

float Level::spawnWallOn(float baseX, int cols, int rows, float floorY, float brickW, float brickH) {
    // La fila 0 es la mas baja y apoya su borde inferior sobre floorY.
    float groundTopY = floorY;
    for (int r = 0; r < rows; ++r) {
        // Cada fila sube una altura de ladrillo respecto de la anterior.
        float y = groundTopY - brickH / 2.0f - r * brickH;
        for (int c = 0; c < cols; ++c) {
            // Separacion de 0.02 entre ladrillos de una misma fila para
            // que no queden en contacto exacto.
            float x = baseX + c * (brickW + 0.02f);
            spawnObstacle(x, y, brickW, brickH);
        }
    }
    // Borde superior de la pared, para apilar otras formaciones encima.
    return groundTopY - rows * brickH;
}

float Level::spawnPyramid(float baseX, int baseCols, float brickW, float brickH) {
    // Piramide apoyada en el piso.
    return spawnPyramidOn(baseX, baseCols, GROUND_Y - GROUND_HALF_HEIGHT, brickW, brickH);
}

float Level::spawnPyramidOn(float baseX, int baseCols, float floorY, float brickW, float brickH) {
    float step = brickW + 0.02f;
    for (int row = 0; row < baseCols; ++row) {
        // Cada fila tiene un ladrillo menos que la inferior, hasta llegar
        // a uno solo en la punta.
        int colsInRow = baseCols - row;
        // Cada fila se desplaza medio ladrillo para quedar centrada sobre
        // la fila de abajo.
        float rowX = baseX + row * (step / 2.0f);
        float y = floorY - brickH / 2.0f - row * brickH;
        for (int c = 0; c < colsInRow; ++c) {
            float x = rowX + c * step;
            spawnObstacle(x, y, brickW, brickH);
        }
    }
    return floorY - baseCols * brickH;
}

void Level::load() {
    // Registra el CollisionManager como listener de contactos del mundo:
    // Box2D invoca su BeginContact cuando dos fixtures empiezan a tocarse.
    world.SetContactListener(&collisionManager);

    // Piso: body estatico rectangular del ancho de la pantalla.
    b2Body* ground = Box2DHelper::CreateRectangularStaticBody(&world, WORLD_WIDTH, 2.0f * GROUND_HALF_HEIGHT);
    ground->SetTransform(b2Vec2(WORLD_WIDTH / 2.0f, GROUND_Y), 0.0f);
    ground->GetFixtureList()->SetFriction(kStaticFriction);

    // Limites del area jugable: pared izquierda, pared derecha y techo.
    // Son bodies estaticos, por lo que ningun objeto puede atravesarlos.
    b2Body* leftWall = Box2DHelper::CreateRectangularStaticBody(&world, kWallThickness, WORLD_HEIGHT);
    leftWall->SetTransform(b2Vec2(kWallThickness / 2.0f, WORLD_HEIGHT / 2.0f), 0.0f);
    leftWall->GetFixtureList()->SetFriction(kStaticFriction);

    b2Body* rightWall = Box2DHelper::CreateRectangularStaticBody(&world, kWallThickness, WORLD_HEIGHT);
    rightWall->SetTransform(b2Vec2(WORLD_WIDTH - kWallThickness / 2.0f, WORLD_HEIGHT / 2.0f), 0.0f);
    rightWall->GetFixtureList()->SetFriction(kStaticFriction);

    b2Body* ceiling = Box2DHelper::CreateRectangularStaticBody(&world, WORLD_WIDTH, kWallThickness);
    ceiling->SetTransform(b2Vec2(WORLD_WIDTH / 2.0f, kWallThickness / 2.0f), 0.0f);
    ceiling->GetFixtureList()->SetFriction(kStaticFriction);
    // El techo sirve de anclaje para los pendulos (ver spawnPendulum).
    ceilingBody = ceiling;

    // Posicion fija del canon en pantalla (pixeles), apoyado sobre el piso.
    cannonPixelPos = sf::Vector2f(LAUNCH_X * SCALE, (GROUND_Y - GROUND_HALF_HEIGHT) * SCALE);

    // Primer ragdoll, cargado en el canon.
    ragdoll = new Ragdoll(&world, b2Vec2(LAUNCH_X, RAGDOLL_SPAWN_Y));

    // Cada nivel concreto crea aqui su formacion de ladrillos.
    configureObstacles();

    fontLoaded = font.loadFromFile("font.ttf");
    if (fontLoaded) {
        hudText.setFont(font);
        hudText.setCharacterSize(14);
        hudText.setFillColor(sf::Color::White);
        hudText.setLineSpacing(1.2f);
    }
}

void Level::respawnRagdoll() {
    // Reemplaza el ragdoll usado por uno nuevo en el canon.
    delete ragdoll;
    ragdoll = new Ragdoll(&world, b2Vec2(LAUNCH_X, RAGDOLL_SPAWN_Y));
    launched = false;
    // Si el boton sigue apretado, no se dispara el nuevo ragdoll hasta soltarlo.
    fireLocked = true;
}

void Level::update(sf::RenderWindow& window) {
    // El apuntado y el disparo solo se procesan si el ragdoll actual no fue
    // disparado y la ventana tiene el foco. sf::Mouse y sf::Keyboard leen el
    // estado global del sistema, por lo que sin esta condicion los clicks o
    // teclas de otras ventanas dispararian el ragdoll.
    if (!launched && window.hasFocus()) {
        // Posicion del mouse convertida a coordenadas de la vista. Se usa
        // mapPixelToCoords porque la vista puede estar escalada por el
        // letterbox cuando la ventana cambia de tamano.
        sf::Vector2f worldPos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        mousePixel = sf::Vector2i(static_cast<int>(worldPos.x), static_cast<int>(worldPos.y));

        // Vector desde el canon hasta el mouse.
        float dx = worldPos.x - cannonPixelPos.x;
        float dy = worldPos.y - cannonPixelPos.y;

        // Angulo del vector con atan2. Se usa -dy porque el eje y de la
        // pantalla crece hacia abajo. El angulo se limita entre -80 y 80
        // grados.
        aimAngleDeg = std::atan2(-dy, dx) * 180.0f / b2_pi;
        aimAngleDeg = std::max(-80.0f, std::min(80.0f, aimAngleDeg));

        // La potencia es proporcional a la distancia entre el mouse y el
        // canon, limitada entre 1 y MAX_POWER.
        float dist = std::sqrt(dx * dx + dy * dy);
        power = std::max(1.0f, std::min(MAX_POWER, dist / 25.0f));

        // Disparo con click izquierdo o con la barra espaciadora, mientras
        // queden ragdolls disponibles.
        bool firePressed = sf::Mouse::isButtonPressed(sf::Mouse::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::Space);

        // Con el disparo bloqueado se ignora el input hasta que se suelten
        // ambos controles (ver lockFire).
        if (fireLocked && !firePressed)
            fireLocked = false;

        if (!fireLocked && livesRemaining > 0 && firePressed) {
            // Impulso con la direccion del angulo (en radianes) y modulo
            // igual a la potencia. El seno es negativo por el eje y.
            float rad = aimAngleDeg * b2_pi / 180.0f;
            b2Vec2 impulse(std::cos(rad) * power, -std::sin(rad) * power);
            ragdoll->launch(impulse);
            launched = true;
            Audio::play(Audio::SHOOT);
            --livesRemaining;
            if (counter) counter->increment();
        }
    }

    // Avanza la simulacion 1/60 de segundo (el framerate esta limitado a 60
    // FPS en Game), con 8 iteraciones de velocidad y 3 de posicion.
    world.Step(1.0f / 60.0f, 8, 3);

    ragdoll->update();
    for (Obstacle* obstacle : obstacles)
        obstacle->update();

    // Si el ragdoll disparado ya se detuvo y el nivel no esta completo:
    // se carga otro si quedan vidas, o el nivel falla si no quedan.
    if (launched && ragdoll->isAtRest(kRestSpeed) && !isComplete()) {
        if (livesRemaining > 0)
            respawnRagdoll();
        else
            failed = true;
    }
}

void Level::renderScenery(sf::RenderWindow& window) {
    // Piso: el sprite (pasto y tierra) se repite en horizontal desde el
    // borde superior del piso hasta el final de la pantalla.
    float groundTopPx = (GROUND_Y - GROUND_HALF_HEIGHT) * SCALE;
    Assets::drawRegion(window, Assets::GROUND, sf::Vector2f(0.0f, groundTopPx),
                       sf::Vector2f(WORLD_WIDTH * SCALE, WORLD_HEIGHT * SCALE - groundTopPx));
}

void Level::render(sf::RenderWindow& window) {
    // Borde del area jugable.
    sf::RectangleShape border(sf::Vector2f(WORLD_WIDTH * SCALE, WORLD_HEIGHT * SCALE));
    border.setPosition(0.0f, 0.0f);
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(sf::Color(90, 90, 100));
    border.setOutlineThickness(2.0f);
    window.draw(border);

    // Canon: ruedas, tubo y base. Es solo visual (sin body de Box2D) y el
    // tubo rota segun aimAngleDeg para apuntar al mouse. La boca forma parte
    // del sprite del tubo.
    Assets::drawCentered(window, Assets::CANNON_WHEEL, sf::Vector2f(cannonPixelPos.x - 16.0f, cannonPixelPos.y + 14.0f), 0.0f, sf::Vector2f(20.0f, 20.0f));
    Assets::drawCentered(window, Assets::CANNON_WHEEL, sf::Vector2f(cannonPixelPos.x + 16.0f, cannonPixelPos.y + 14.0f), 0.0f, sf::Vector2f(20.0f, 20.0f));

    // El tubo de 66 x 20 pixeles gira alrededor de un punto a 8 pixeles de
    // su extremo trasero: se dibuja centrado y se lo desplaza 25 pixeles
    // (33 - 8) en la direccion de apuntado para que ese punto quede sobre
    // la base.
    float rad = aimAngleDeg * b2_pi / 180.0f;
    sf::Vector2f barrelCenter(cannonPixelPos.x + std::cos(rad) * 25.0f, cannonPixelPos.y - std::sin(rad) * 25.0f);
    Assets::drawCentered(window, Assets::CANNON_BARREL, barrelCenter, -aimAngleDeg, sf::Vector2f(66.0f, 20.0f));

    Assets::drawCentered(window, Assets::CANNON_BASE, cannonPixelPos, 0.0f, sf::Vector2f(48.0f, 48.0f));

    // Cuerdas de los pendulos: segmento entre los dos puntos de anclaje de
    // cada distance joint.
    for (b2DistanceJoint* rope : ropes)
        drawSegment(window, rope->GetAnchorA(), rope->GetAnchorB(), 3.0f, sf::Color(170, 140, 90));

    // Rieles de los arietes, con un tope en cada extremo.
    for (const Rail& rail : rails) {
        drawSegment(window, rail.from, rail.to, 4.0f, sf::Color(80, 80, 90));
        drawSegment(window, b2Vec2(rail.from.x, rail.from.y - 0.35f), b2Vec2(rail.from.x, rail.from.y + 0.35f), 5.0f, sf::Color(80, 80, 90));
        drawSegment(window, b2Vec2(rail.to.x, rail.to.y - 0.35f), b2Vec2(rail.to.x, rail.to.y + 0.35f), 5.0f, sf::Color(80, 80, 90));
    }

    for (Obstacle* obstacle : obstacles)
        obstacle->draw(window);

    // El ragdoll solo se dibuja una vez disparado; antes permanece oculto.
    if (launched)
        ragdoll->draw(window);

    if (!launched) {
        // Mira en la posicion del mouse.
        sf::CircleShape crosshair(8.0f);
        crosshair.setOrigin(8.0f, 8.0f);
        crosshair.setPosition(static_cast<float>(mousePixel.x), static_cast<float>(mousePixel.y));
        crosshair.setFillColor(sf::Color::Transparent);
        crosshair.setOutlineColor(sf::Color::Red);
        crosshair.setOutlineThickness(2.0f);
        window.draw(crosshair);

        // Barra de fuerza (lado izquierdo): representa el valor de "power",
        // que se recalcula en update() segun la distancia del mouse al canon.
        const float barX = 24.0f;
        const float barY = 110.0f;
        const float barWidth = 22.0f;
        const float barHeight = 280.0f;
        const float barPad = 3.0f;

        sf::RectangleShape barBg(sf::Vector2f(barWidth, barHeight));
        barBg.setPosition(barX, barY);
        barBg.setFillColor(sf::Color(15, 15, 20, 150));
        barBg.setOutlineColor(sf::Color(90, 90, 100, 150));
        barBg.setOutlineThickness(2.0f);
        window.draw(barBg);

        // Proporcion de la barra a rellenar (entre 0 y 1).
        float ratio = (power - 1.0f) / (MAX_POWER - 1.0f);
        ratio = std::max(0.0f, std::min(1.0f, ratio));
        float innerHeight = barHeight - barPad * 2.0f;
        float fillHeight = innerHeight * ratio;

        // El relleno crece de abajo hacia arriba. El color depende del
        // nivel de potencia: verde (baja), amarillo (media) y rojo (alta).
        sf::RectangleShape barFill(sf::Vector2f(barWidth - barPad * 2.0f, fillHeight));
        barFill.setPosition(barX + barPad, barY + barPad + (innerHeight - fillHeight));
        sf::Color fillColor = ratio < 0.5f
            ? sf::Color(80, 200, 90)
            : (ratio < 0.8f ? sf::Color(230, 200, 60) : sf::Color(220, 70, 60));
        barFill.setFillColor(fillColor);
        window.draw(barFill);

        if (fontLoaded) {
            sf::Text barLabel;
            barLabel.setFont(font);
            barLabel.setString("FUERZA");
            barLabel.setCharacterSize(13);
            barLabel.setFillColor(sf::Color::White);
            sf::FloatRect labelBounds = barLabel.getLocalBounds();
            barLabel.setOrigin(labelBounds.left + labelBounds.width / 2.0f, 0.0f);
            barLabel.setPosition(barX + barWidth / 2.0f, barY - 20.0f);
            window.draw(barLabel);
        }
    }

    if (fontLoaded) {
        // HUD superior centrado: estado del disparo, nivel, puntaje contra
        // el objetivo y ragdolls restantes.
        std::string line1 = launched ? "Bombita lanzado!" : "Click o ESPACIO para disparar";
        std::string line2 = "Nivel " + std::to_string(levelNumber)
            + "   Puntaje " + std::to_string(collisionManager.getHits() * POINTS_PER_BRICK) + "/" + std::to_string(requiredScore)
            + "   Vidas " + std::to_string(livesRemaining) + "/" + std::to_string(MAX_LIVES);
        hudText.setString(line1 + "\n" + line2);

        // El origen se calcula con el ancho real del texto para mantenerlo
        // centrado sin importar la cantidad de digitos.
        sf::FloatRect bounds = hudText.getLocalBounds();
        hudText.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top);
        hudText.setPosition(WORLD_WIDTH * SCALE / 2.0f, 12.0f);

        // Panel semitransparente de fondo para mejorar la legibilidad.
        sf::RectangleShape panel(sf::Vector2f(bounds.width + 24.0f, bounds.height + 26.0f));
        panel.setOrigin(panel.getSize().x / 2.0f, 0.0f);
        panel.setPosition(WORLD_WIDTH * SCALE / 2.0f, 4.0f);
        panel.setFillColor(sf::Color(15, 15, 20, 215));
        panel.setOutlineColor(sf::Color(90, 90, 100, 150));
        panel.setOutlineThickness(1.0f);
        window.draw(panel);
        window.draw(hudText);

        // Ayuda de la tecla de pausa, alineada a la derecha en la parte
        // inferior (el centro queda libre para los textos de los menus).
        sf::Text pauseHint("ESC o P: pausa", font, 14);
        pauseHint.setFillColor(sf::Color(150, 150, 160));
        sf::FloatRect hintBounds = pauseHint.getLocalBounds();
        pauseHint.setOrigin(hintBounds.left + hintBounds.width, hintBounds.top + hintBounds.height / 2.0f);
        pauseHint.setPosition(WORLD_WIDTH * SCALE - 14.0f, WORLD_HEIGHT * SCALE - 18.0f);
        window.draw(pauseHint);
    }
}

int Level::getHits() const {
    return collisionManager.getHits();
}

bool Level::isComplete() const {
    // Completo: todos los ladrillos fueron derribados (los bloques de piedra
    // y de acero no cuentan). No es la unica condicion de avance; Game
    // tambien permite pasar de nivel al alcanzar el puntaje objetivo (ver
    // Game::update).
    return brickCount > 0 && collisionManager.getHits() >= brickCount;
}
