#include "Level3.h"

// Puntaje requerido para avanzar: 600 (6 ladrillos).
Level3::Level3(Counter* counter) : Level(counter, 3, 600) {
    load();
}

void Level3::configureObstacles() {
    // Dos torres de 2 columnas x 8 filas, separadas por un espacio.
    spawnWall(18.5f, 2, 8);
    spawnWall(23.5f, 2, 8);
}
