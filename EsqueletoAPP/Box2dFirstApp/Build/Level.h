#pragma once
#include <SFML/Graphics.hpp>
#include <box2d/box2d.h>
#include <vector>
#include "CollisionManager.h"
#include "Obstacle.h"
#include "Ragdoll.h"
#include "Counter.h"

// Clase base de los niveles. Concentra lo comun a todos: mundo de Box2D,
// piso, limites de pantalla, canon, apuntado, disparo y HUD. Cada nivel
// concreto (Level1..Level5) solo define la disposicion de sus ladrillos
// redefiniendo configureObstacles() (patron Template Method).
class Level {
public:
    // Puntos que otorga cada ladrillo derribado.
    static constexpr int POINTS_PER_BRICK = 100;

    explicit Level(Counter* counter, int levelNumber = 1, int requiredScore = 200);
    virtual ~Level();

    // load() crea el piso, los limites, el canon y los ladrillos.
    // update() avanza la simulacion un frame y procesa el input.
    // render() dibuja todos los elementos del nivel.
    void load();
    void update(sf::RenderWindow& window);
    void render(sf::RenderWindow& window);

    // Dibuja el piso. Es igual en todos los niveles y tambien se ve detras
    // de los menus, por lo que Game lo invoca para cualquier estado.
    static void renderScenery(sf::RenderWindow& window);

    // El nivel esta completo cuando todos los ladrillos fueron derribados.
    bool isComplete() const;
    // El nivel fallo cuando se agotaron los ragdolls sin completarlo.
    bool isFailed() const { return failed; }
    // Cantidad de ladrillos derribados en este nivel.
    int getHits() const;

    // Bloquea el disparo hasta que se suelten el click y la barra
    // espaciadora. Evita que el click usado para confirmar una opcion de
    // menu (o mantener apretado el boton) dispare el canon de inmediato.
    void lockFire() { fireLocked = true; }

protected:
    // Cada nivel define aqui su formacion de ladrillos (spawnWall,
    // spawnPyramid y spawnPyramidOn) y sus elementos fijos y articulados
    // (spawnStone, spawnPendulum y spawnRam).
    virtual void configureObstacles() = 0;

    // Crea un ladrillo en la posicion (x, y).
    void spawnObstacle(float x, float y, float w = 0.6f, float h = 0.35f);

    // Bloque de piedra estatico con centro en (x, y). No se mueve cuando el
    // ragdoll lo golpea ni suma puntos.
    void spawnStone(float x, float y, float w, float h);
    // Igual que spawnStone, pero apoyado sobre el piso (x es el centro).
    void spawnStoneOnGround(float x, float w, float h);

    // Pendulo: bloque de acero colgado del techo con un distance joint. La
    // cuerda se fija al techo en anchorX y el bloque, en reposo, tendria su
    // centro en (anchorX, bobCenterY); de ahi sale la longitud de la cuerda.
    // El bloque arranca desplazado startOffsetX metros en horizontal, por lo
    // que oscila solo entre anchorX - startOffsetX y anchorX + startOffsetX
    // y actua como una compuerta que se abre y se cierra.
    void spawnPendulum(float anchorX, float bobCenterY, float w, float h, float startOffsetX);

    // Ariete: bloque de acero montado sobre un riel horizontal con un
    // prismatic joint. Parte en (startX, y) y puede deslizarse hacia la
    // derecha hasta travel metros.
    void spawnRam(float startX, float y, float travel, float w, float h);

    // Pared apoyada en el piso. Devuelve el borde superior de la fila mas
    // alta, para poder apilar otra formacion encima (ver spawnPyramidOn).
    float spawnWall(float baseX, int cols, int rows, float brickW = 0.55f, float brickH = 0.35f);
    // Igual que spawnWall, pero apoyada sobre floorY (por ejemplo, el borde
    // superior de un bloque de piedra).
    float spawnWallOn(float baseX, int cols, int rows, float floorY, float brickW = 0.55f, float brickH = 0.35f);
    // Piramide apoyada en el piso: baseCols ladrillos en la fila inferior,
    // con un ladrillo menos en cada fila superior.
    float spawnPyramid(float baseX, int baseCols, float brickW = 0.55f, float brickH = 0.35f);
    // Piramide apoyada sobre floorY (borde superior de otra formacion).
    float spawnPyramidOn(float baseX, int baseCols, float floorY, float brickW = 0.55f, float brickH = 0.35f);

    // Pixeles por metro (conversion de unidades de Box2D a SFML).
    static constexpr float SCALE = 30.0f;
    // Dimensiones del area jugable en metros (ventana de 800x600 pixeles).
    static constexpr float WORLD_WIDTH = 800.0f / SCALE;
    static constexpr float WORLD_HEIGHT = 600.0f / SCALE;
    // Posicion vertical (centro) y semi-altura del piso.
    static constexpr float GROUND_Y = 17.0f;
    static constexpr float GROUND_HALF_HEIGHT = 0.5f;
    // Posicion horizontal del canon.
    static constexpr float LAUNCH_X = 2.5f;
    // Altura (centro del torso) a la que se carga cada ragdoll. Queda por
    // encima del piso para que las piernas no nazcan incrustadas en el.
    static constexpr float RAGDOLL_SPAWN_Y = GROUND_Y - 1.6f;
    static constexpr float MAX_POWER = 12.0f;
    // Cantidad de ragdolls (disparos) disponibles por nivel.
    static constexpr int MAX_LIVES = 5;

    b2World world;
    CollisionManager collisionManager;
    // Todos los bloques del nivel (ladrillos, piedras y aceros).
    std::vector<Obstacle*> obstacles;
    // Cantidad de ladrillos (los unicos que suman puntos).
    int brickCount;
    // Techo del area jugable: punto de anclaje de los pendulos.
    b2Body* ceilingBody;
    // Distance joints de los pendulos, para dibujar su cuerda.
    std::vector<b2DistanceJoint*> ropes;
    // Rieles de los prismatic joints (extremos en metros), para dibujarlos.
    struct Rail {
        b2Vec2 from;
        b2Vec2 to;
    };
    std::vector<Rail> rails;
    Ragdoll* ragdoll;
    Counter* counter;

    int livesRemaining;
    bool failed;
    // Numero de nivel y puntaje requerido para avanzar. Se reciben desde
    // Game y se usan solo para mostrarlos en el HUD.
    int levelNumber;
    int requiredScore;

    // Angulo (grados) y potencia del disparo, calculados a partir de la
    // posicion del mouse respecto del canon.
    float aimAngleDeg;
    float power;
    // Indica si el ragdoll actual ya fue disparado. Mientras es true no se
    // actualiza el apuntado.
    bool launched;
    bool fireLocked;
    sf::Vector2f cannonPixelPos;
    sf::Vector2i mousePixel;

    sf::Font font;
    bool fontLoaded;
    sf::Text hudText;

private:
    // Elimina el ragdoll usado y carga uno nuevo en el canon.
    void respawnRagdoll();
};
