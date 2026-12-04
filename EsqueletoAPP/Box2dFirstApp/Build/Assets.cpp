#include "Assets.h"

namespace {
    // Archivo y color de respaldo de cada textura, en el orden de Assets::Id.
    struct AssetInfo {
        const char* file;
        sf::Color fallback;
        // Textura que se repite al ser mas chico el sprite que el area a
        // cubrir.
        bool repeated;
    };

    const AssetInfo kAssets[Assets::COUNT] = {
        { "assets/brick.png",         sf::Color(139, 94, 60),   false },
        { "assets/brick_hit.png",     sf::Color(200, 80, 80),   false },
        { "assets/stone.png",         sf::Color(120, 120, 130), true  },
        { "assets/steel_square.png",  sf::Color(70, 80, 100),   false },
        { "assets/steel_wide.png",    sf::Color(70, 80, 100),   false },
        { "assets/ground.png",        sf::Color(60, 110, 60),   true  },
        { "assets/background.png",    sf::Color(30, 30, 40),    true  },
        { "assets/head.png",          sf::Color(40, 40, 55),    false },
        { "assets/torso.png",         sf::Color(70, 130, 200),  false },
        { "assets/arm.png",           sf::Color(70, 130, 200),  false },
        { "assets/leg.png",           sf::Color(50, 90, 150),   false },
        { "assets/cannon_barrel.png", sf::Color(60, 60, 70),    false },
        { "assets/cannon_base.png",   sf::Color(100, 100, 114), false },
        { "assets/cannon_wheel.png",  sf::Color(45, 45, 52),    false }
    };
}

Assets* Assets::current = nullptr;

Assets::Assets() {
    for (int i = 0; i < COUNT; ++i) {
        if (!textures[i].loadFromFile(kAssets[i].file)) {
            // Sin el archivo se crea una imagen de 8 x 8 pixeles de un solo
            // color, para que el juego siga siendo jugable.
            sf::Image fallback;
            fallback.create(8, 8, kAssets[i].fallback);
            textures[i].loadFromImage(fallback);
        }
        // El suavizado evita bordes dentados cuando el sprite se escala.
        textures[i].setSmooth(true);
        textures[i].setRepeated(kAssets[i].repeated);
    }
    current = this;
}

Assets::~Assets() {
    if (current == this)
        current = nullptr;
}

void Assets::drawCentered(sf::RenderWindow& window, Id id, const sf::Vector2f& center,
                          float angleDeg, const sf::Vector2f& size, bool tiled) {
    if (!current)
        return;

    sf::Sprite sprite(current->textures[id]);
    if (tiled) {
        // Mosaico: el area visible de la textura se amplia al tamano del
        // bloque, sin escalar.
        sprite.setTextureRect(sf::IntRect(0, 0, static_cast<int>(size.x), static_cast<int>(size.y)));
    } else {
        // Escala para que el sprite ocupe exactamente size pixeles.
        sf::Vector2u texSize = current->textures[id].getSize();
        sprite.setScale(size.x / static_cast<float>(texSize.x), size.y / static_cast<float>(texSize.y));
    }
    // El origen se coloca en el centro del area dibujada, de modo que la
    // posicion y la rotacion coincidan con las del body de Box2D.
    sprite.setOrigin(size.x / sprite.getScale().x / 2.0f, size.y / sprite.getScale().y / 2.0f);
    sprite.setPosition(center);
    sprite.setRotation(angleDeg);
    window.draw(sprite);
}

void Assets::drawRegion(sf::RenderWindow& window, Id id, const sf::Vector2f& topLeft, const sf::Vector2f& size) {
    if (!current)
        return;

    sf::Sprite sprite(current->textures[id]);
    sprite.setTextureRect(sf::IntRect(0, 0, static_cast<int>(size.x), static_cast<int>(size.y)));
    sprite.setPosition(topLeft);
    window.draw(sprite);
}
