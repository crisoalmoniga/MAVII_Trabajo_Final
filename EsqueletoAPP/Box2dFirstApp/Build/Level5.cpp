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
    // Escudo de piedra estatico delante de la torre derecha: la protege de
    // los tiros directos.
    spawnStoneOnGround(23.3f, 0.7f, 2.6f);
    // Pendulo (distance joint) que oscila solo, de 7.7 a 11.3 m: compuerta
    // cerca del canon que cierra el camino bajo.
    spawnPendulum(9.5f, 15.2f, 0.8f, 0.8f, -1.8f);
    // Ariete (prismatic joint) frente a la torre izquierda: desliza por el
    // riel hacia ella cuando lo golpean.
    spawnRam(12.6f, 15.4f, 2.1f, 0.9f, 0.6f);
}
