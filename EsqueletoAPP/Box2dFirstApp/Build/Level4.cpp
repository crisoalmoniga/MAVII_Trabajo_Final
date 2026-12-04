#include "Level4.h"

Level4::Level4(Counter* counter, int requiredScore) : Level(counter, 4, requiredScore) {
    load();
}

void Level4::configureObstacles() {
    // Base de 5 columnas x 4 filas. spawnWall devuelve la altura de su
    // borde superior, que se usa como apoyo de la piramide superior.
    float top = spawnWall(17.5f, 5, 4);
    spawnPyramidOn(18.07f, 3, top);
    // Escudo de piedra estatico: obliga a disparar en arco.
    spawnStoneOnGround(15.4f, 0.7f, 2.4f);
    // Pendulo (distance joint) detras del escudo, frente a la pared.
    spawnPendulum(16.5f, 15.0f, 0.8f, 0.8f);
}
