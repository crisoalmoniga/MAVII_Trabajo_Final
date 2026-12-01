#pragma once
#include "Level.h"

// Nivel 3: dos torres separadas.
class Level3 : public Level {
public:
    explicit Level3(Counter* counter = nullptr);

protected:
    void configureObstacles() override;
};
