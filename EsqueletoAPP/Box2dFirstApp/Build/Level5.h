#pragma once
#include "Level.h"

// Nivel 5: dos torres laterales y un castillo central con una piramide.
class Level5 : public Level {
public:
    explicit Level5(Counter* counter = nullptr);

protected:
    void configureObstacles() override;
};
