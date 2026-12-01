#pragma once
#include "Level.h"

// Nivel 4: fortaleza formada por una pared ancha con una piramide encima.
class Level4 : public Level {
public:
    explicit Level4(Counter* counter = nullptr);

protected:
    void configureObstacles() override;
};
