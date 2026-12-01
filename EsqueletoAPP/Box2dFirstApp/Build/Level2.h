#pragma once
#include "Level.h"

// Nivel 2: piramide de ladrillos.
class Level2 : public Level {
public:
    explicit Level2(Counter* counter = nullptr);

protected:
    void configureObstacles() override;
};
