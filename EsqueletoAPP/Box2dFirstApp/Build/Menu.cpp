#include "Menu.h"

namespace {
    // Centra el origen del texto en su propio ancho y alto (getLocalBounds),
    // de modo que setPosition(400, y) lo ubique en el centro horizontal de
    // la pantalla (800 / 2) sin importar su longitud.
    void centerOrigin(sf::Text& text) {
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
    }
}

Menu::Menu(sf::RenderWindow& window) : startPressed(false) {
    font.loadFromFile("font.ttf");

    // Titulo con contorno oscuro para que resalte sobre el fondo.
    title.setFont(font);
    title.setString("TP Final MAVII");
    title.setCharacterSize(52);
    title.setFillColor(sf::Color::White);
    title.setOutlineColor(sf::Color(20, 20, 25));
    title.setOutlineThickness(3.0f);
    centerOrigin(title);
    title.setPosition(400.0f, 160.0f);

    // Instruccion para comenzar, debajo del titulo.
    startText.setFont(font);
    startText.setString("Presiona ENTER para empezar");
    startText.setCharacterSize(24);
    startText.setFillColor(sf::Color(225, 225, 225));
    centerOrigin(startText);
    startText.setPosition(400.0f, 340.0f);
}

void Menu::draw(sf::RenderWindow& window) {
    window.draw(title);
    window.draw(startText);
}

bool Menu::isStartPressed() {
    // Una vez presionado ENTER, el estado queda en true aunque se suelte la tecla.
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Enter)) {
        startPressed = true;
    }
    return startPressed;
}
