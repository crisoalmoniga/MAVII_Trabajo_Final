#include "Level5.h"

// Puntaje requerido para avanzar: 1000 (10 ladrillos).
Level5::Level5(Counter* counter) : Level(counter, 5, 1000) {
    load();
}

void Level5::configureObstacles() {
    // Torre izquierda, castillo central (pared de 4x5 con una piramide
    // encima) y torre derecha.
    spawnWall(15.5f, 2, 9);
    float top = spawnWall(19.0f, 4, 5);
    spawnPyramidOn(20.3f, 3, top);
    spawnWall(24.5f, 2, 9);
}
