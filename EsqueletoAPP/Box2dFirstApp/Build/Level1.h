#pragma once
#include "Level.h"

// Nivel 1: pared rectangular simple.
class Level1 : public Level {
public:
    explicit Level1(Counter* counter = nullptr);

protected:
    void configureObstacles() override;
};
