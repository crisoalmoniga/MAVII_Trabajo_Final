#include "Level2.h"

Level2::Level2(Counter* counter, int requiredScore) : Level(counter, 2, requiredScore) {
    load();
}

void Level2::configureObstacles() {
    // Piramide con base de 6 ladrillos.
    spawnPyramid(18.5f, 6);
    // Bloque de piedra estatico detras de la piramide.
    spawnStoneOnGround(22.4f, 0.8f, 1.0f);
    // Pendulo (distance joint) delante de la piramide: al ser golpeado
    // oscila y empuja los ladrillos.
    spawnPendulum(16.3f, 15.5f, 0.8f, 0.8f);
}
