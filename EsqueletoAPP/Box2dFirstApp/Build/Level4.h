#pragma once
#include "Level.h"

// Nivel 4: fortaleza formada por una pared ancha con una piramide encima.
class Level4 : public Level {
public:
    // requiredScore: puntaje a obtener en el nivel para avanzar. Lo define Game segun el
    // perfil de dificultad; el valor por defecto corresponde al perfil Normal.
    explicit Level4(Counter* counter = nullptr, int requiredScore = 800);

protected:
    void configureObstacles() override;
};
