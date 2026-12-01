#include "Level1.h"

// Puntaje requerido para avanzar: 200 (2 ladrillos). No es necesario
// derribar toda la pared.
Level1::Level1(Counter* counter) : Level(counter, 1, 200) {
    load();
}

void Level1::configureObstacles() {
    // Pared de 3 columnas x 6 filas.
    spawnWall(19.5f, 3, 6);
}
