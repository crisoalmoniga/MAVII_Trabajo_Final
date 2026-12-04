#include "Level3.h"

Level3::Level3(Counter* counter, int requiredScore) : Level(counter, 3, requiredScore) {
    load();
}

void Level3::configureObstacles() {
    // Dos torres de 2 columnas x 8 filas, separadas por un espacio.
    spawnWall(18.5f, 2, 8);
    spawnWall(23.5f, 2, 8);
    // Losa de piedra estatica en el espacio entre las torres.
    spawnStoneOnGround(21.3f, 1.4f, 0.6f);
    // Ariete (prismatic joint) frente a la primera torre: al golpearlo
    // desliza por el riel hacia los ladrillos.
    spawnRam(15.0f, 15.4f, 3.0f, 0.9f, 0.6f);
}
