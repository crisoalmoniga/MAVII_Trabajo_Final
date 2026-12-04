#pragma once
#include "Level.h"

// Nivel 1: pared rectangular simple.
class Level1 : public Level {
public:
    // requiredScore: puntaje a obtener en el nivel para avanzar. Lo define Game segun el
    // perfil de dificultad; el valor por defecto corresponde al perfil Normal.
    explicit Level1(Counter* counter = nullptr, int requiredScore = 200);

protected:
    void configureObstacles() override;
};
