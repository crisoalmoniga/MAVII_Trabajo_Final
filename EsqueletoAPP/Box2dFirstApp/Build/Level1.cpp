#include "Level1.h"

Level1::Level1(Counter* counter, int requiredScore) : Level(counter, 1, requiredScore) {
    load();
}

void Level1::configureObstacles() {
    // Pared de 3 columnas x 6 filas.
    spawnWall(19.5f, 3, 6);
}
