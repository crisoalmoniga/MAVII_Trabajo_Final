#pragma once
#include "Level.h"

// Nivel 3: dos torres separadas.
class Level3 : public Level {
public:
    // requiredScore: puntaje a obtener en el nivel para avanzar. Lo define Game segun el
    // perfil de dificultad; el valor por defecto corresponde al perfil Normal.
    explicit Level3(Counter* counter = nullptr, int requiredScore = 600);

protected:
    void configureObstacles() override;
};
