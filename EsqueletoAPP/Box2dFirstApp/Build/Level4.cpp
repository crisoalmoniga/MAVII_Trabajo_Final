#include "Level4.h"

// Puntaje requerido para avanzar: 800 (8 ladrillos).
Level4::Level4(Counter* counter) : Level(counter, 4, 800) {
    load();
}

void Level4::configureObstacles() {
    // Base de 5 columnas x 4 filas. spawnWall devuelve la altura de su
    // borde superior, que se usa como apoyo de la piramide superior.
    float top = spawnWall(17.5f, 5, 4);
    spawnPyramidOn(19.0f, 3, top);
}
