#include "Level4.h"

Level4::Level4(Counter* counter, int requiredScore) : Level(counter, 4, requiredScore) {
    load();
}

void Level4::configureObstacles() {
    // Base de 5 columnas x 4 filas. spawnWall devuelve la altura de su
    // borde superior, que se usa como apoyo de la piramide superior.
    float top = spawnWall(17.5f, 5, 4);
    spawnPyramidOn(18.07f, 3, top);
    // Escudo alto de piedra estatico delante de la pared: bloquea el tiro
    // directo y obliga a disparar en arco.
    spawnStoneOnGround(16.3f, 0.7f, 2.4f);
    // Pendulo (distance joint) que oscila solo, de 11.5 a 15.3 m, antes del
    // escudo: es una compuerta que hay que cruzar con el tiro en arco.
    spawnPendulum(13.4f, 15.1f, 0.8f, 0.8f, -1.9f);
}
