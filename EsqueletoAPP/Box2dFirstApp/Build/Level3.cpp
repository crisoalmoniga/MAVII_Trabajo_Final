#include "Level3.h"

Level3::Level3(Counter* counter, int requiredScore) : Level(counter, 3, requiredScore) {
    load();
}

void Level3::configureObstacles() {
    // Dos torres de 2 columnas x 8 filas, separadas por un espacio.
    spawnWall(18.5f, 2, 8);
    spawnWall(23.5f, 2, 8);
}
