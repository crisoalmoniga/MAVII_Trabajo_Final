#include "Level1.h"

Level1::Level1(Counter* counter, int requiredScore) : Level(counter, 1, requiredScore) {
    load();
}

void Level1::configureObstacles() {
    // Base de piedra estatica: eleva la pared, por lo que obliga a apuntar
    // mas alto, y no se mueve aunque el Bombita la golpee.
    spawnStoneOnGround(20.07f, 2.1f, 0.9f);
    // Pared de 3 columnas x 6 filas apoyada sobre la base (borde superior
    // de la piedra: 0.9 m por encima del piso).
    spawnWallOn(19.5f, 3, 6, GROUND_Y - GROUND_HALF_HEIGHT - 0.9f);
}
