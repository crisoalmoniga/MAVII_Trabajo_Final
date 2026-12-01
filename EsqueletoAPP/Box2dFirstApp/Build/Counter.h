#pragma once
#include <SFML/Graphics.hpp>

// Panel de HUD en la esquina superior derecha. Muestra la cantidad total de
// disparos y el puntaje acumulado de todo el juego (no se reinicia entre
// niveles, a diferencia del puntaje mostrado por Level).
class Counter {
public:
    Counter();
    void update();
    void draw(sf::RenderWindow& window);
    // Incrementa el contador cada vez que Level dispara un ragdoll.
    void increment();
    int getCount() const;
    // Reinicia disparos y puntaje (nueva partida).
    void reset();

    // Establece el puntaje total (calculado en Game a partir de los
    // ladrillos derribados).
    void setScore(int newScore);

private:
    int count;
    int score;
    sf::Font font;
    sf::Text text;
};
