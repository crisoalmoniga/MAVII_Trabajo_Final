#include "Level2.h"

Level2::Level2(Counter* counter, int requiredScore) : Level(counter, 2, requiredScore) {
    load();
}

void Level2::configureObstacles() {
    // Piramide con base de 6 ladrillos.
    spawnPyramid(18.5f, 6);
}
