#pragma once
#include "Level.h"

// Nivel 2: piramide de ladrillos.
class Level2 : public Level {
public:
    // requiredScore: puntaje a obtener en el nivel para avanzar. Lo define Game segun el
    // perfil de dificultad; el valor por defecto corresponde al perfil Normal.
    explicit Level2(Counter* counter = nullptr, int requiredScore = 400);

protected:
    void configureObstacles() override;
};
