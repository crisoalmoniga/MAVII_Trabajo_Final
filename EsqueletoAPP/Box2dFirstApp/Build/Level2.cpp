#include "Level2.h"

// Puntaje requerido para avanzar: 400 (4 ladrillos).
Level2::Level2(Counter* counter) : Level(counter, 2, 400) {
    load();
}

void Level2::configureObstacles() {
    // Piramide con base de 6 ladrillos.
    spawnPyramid(18.5f, 6);
}
