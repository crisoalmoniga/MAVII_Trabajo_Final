#pragma once
#include <SFML/Graphics.hpp>

// Texturas del juego (sprites). Se cargan una sola vez desde la carpeta
// assets/ (ubicada junto al ejecutable, igual que font.ttf) y se comparten
// entre todas las clases mediante funciones estaticas. Si falta algun
// archivo se usa una textura de color liso en su lugar, de modo que el
// juego sigue funcionando.
class Assets {
public:
    enum Id {
        BRICK,          // ladrillo
        BRICK_HIT,      // ladrillo golpeado (con grietas)
        STONE,          // piedra (se repite como mosaico)
        STEEL_SQUARE,   // acero, bloque cuadrado
        STEEL_WIDE,     // acero, bloque alargado
        GROUND,         // piso y tierra (se repite en horizontal)
        BACKGROUND,     // fondo de 800 x 600
        HEAD,           // cabeza del Bombita
        TORSO,
        ARM,
        LEG,
        CANNON_BARREL,
        CANNON_BASE,
        CANNON_WHEEL,
        COUNT
    };

    Assets();
    ~Assets();

    // Dibuja la textura con su centro en center (pixeles), rotada angleDeg
    // grados y estirada para ocupar size pixeles. Si tiled es true la
    // textura no se estira: se repite hasta cubrir size (para la piedra).
    static void drawCentered(sf::RenderWindow& window, Id id, const sf::Vector2f& center,
                             float angleDeg, const sf::Vector2f& size, bool tiled = false);

    // Dibuja la textura con su esquina superior izquierda en topLeft,
    // repetida hasta cubrir size (piso y fondo).
    static void drawRegion(sf::RenderWindow& window, Id id, const sf::Vector2f& topLeft, const sf::Vector2f& size);

private:
    // Instancia activa, usada por las funciones estaticas.
    static Assets* current;

    sf::Texture textures[COUNT];
};
