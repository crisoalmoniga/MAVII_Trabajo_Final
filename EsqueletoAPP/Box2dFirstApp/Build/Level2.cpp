#include "Level2.h"

Level2::Level2(Counter* counter, int requiredScore) : Level(counter, 2, requiredScore) {
    load();
}

void Level2::configureObstacles() {
    // Piramide con base de 6 ladrillos.
    spawnPyramid(18.5f, 6);
    // Escudo bajo de piedra estatico delante de la piramide: protege la
    // base de los tiros rasantes, por lo que conviene disparar en arco.
    spawnStoneOnGround(17.6f, 0.6f, 1.1f);
    // Pendulo (distance joint) que oscila solo, de 13.0 a 16.6 m: cierra el
    // camino bajo del canon y golpea al Bombita si cruza en mal momento.
    // Sus extremos quedan antes del escudo, por lo que nunca toca la
    // piramide.
    spawnPendulum(14.8f, 15.5f, 0.8f, 0.8f, -1.8f);
}
