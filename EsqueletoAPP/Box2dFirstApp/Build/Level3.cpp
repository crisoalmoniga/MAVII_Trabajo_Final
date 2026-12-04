#include "Level3.h"

Level3::Level3(Counter* counter, int requiredScore) : Level(counter, 3, requiredScore) {
    load();
}

void Level3::configureObstacles() {
    // Torre izquierda de 2 columnas x 8 filas, apoyada en el piso.
    spawnWall(18.5f, 2, 8);
    // Torre derecha sobre una base de piedra estatica: queda mas alta que
    // la izquierda y la base no se puede derribar.
    spawnStoneOnGround(23.785f, 1.4f, 1.0f);
    spawnWallOn(23.5f, 2, 8, GROUND_Y - GROUND_HALF_HEIGHT - 1.0f);
    // Ariete (prismatic joint) frente a la torre izquierda: al golpearlo
    // desliza por el riel y empuja los ladrillos de la base.
    spawnRam(15.0f, 15.4f, 3.0f, 0.9f, 0.6f);
}
