#pragma once
#include "Level.h"

// Nivel 5: dos torres laterales y un castillo central con una piramide.
class Level5 : public Level {
public:
    // requiredScore: puntaje a obtener en el nivel para avanzar. Lo define Game segun el
    // perfil de dificultad; el valor por defecto corresponde al perfil Normal.
    explicit Level5(Counter* counter = nullptr, int requiredScore = 1000);

protected:
    void configureObstacles() override;
};
