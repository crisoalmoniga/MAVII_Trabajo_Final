#include "Level5.h"

Level5::Level5(Counter* counter, int requiredScore) : Level(counter, 5, requiredScore) {
    load();
}

void Level5::configureObstacles() {
    // Torre izquierda, castillo central (pared de 4x5 con una piramide
    // encima) y torre derecha.
    spawnWall(15.5f, 2, 9);
    float top = spawnWall(19.0f, 4, 5);
    spawnPyramidOn(19.29f, 3, top);
    spawnWall(24.5f, 2, 9);
    // Bloque de piedra estatico entre el castillo y la torre derecha.
    spawnStoneOnGround(22.6f, 1.0f, 1.3f);
    // Pendulo (distance joint) en el hueco entre la torre izquierda y el
    // castillo.
    spawnPendulum(17.5f, 15.2f, 0.8f, 0.8f);
    // Ariete (prismatic joint) frente a la torre izquierda.
    spawnRam(12.0f, 15.4f, 3.0f, 0.9f, 0.6f);
}
