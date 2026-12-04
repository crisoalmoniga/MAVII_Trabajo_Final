#include "Level1.h"

Level1::Level1(Counter* counter, int requiredScore) : Level(counter, 1, requiredScore) {
    load();
}

void Level1::configureObstacles() {
    // Pared de 3 columnas x 6 filas.
    spawnWall(19.5f, 3, 6);
    // Dos postes de piedra (estaticos) a los costados de la pared. No se
    // mueven aunque el Bombita los golpee.
    spawnStoneOnGround(18.95f, 0.4f, 1.2f);
    spawnStoneOnGround(21.2f, 0.4f, 1.2f);
}
