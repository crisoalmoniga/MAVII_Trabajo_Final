#include "Counter.h"
#include <string>

namespace {
    // Ancho de la vista logica del juego (no el de la ventana real, que
    // puede variar al estirarse; ver el letterbox en Game).
    constexpr float kViewWidth = 800.0f;
    constexpr float kRightMargin = 10.0f;
    constexpr float kPanelPadX = 16.0f;
    constexpr float kPanelPadY = 10.0f;
}

Counter::Counter() : count(0), score(0) {
    font.loadFromFile("font.ttf");
    text.setFont(font);
    text.setCharacterSize(15);
    text.setFillColor(sf::Color::White);
    text.setLineSpacing(1.2f);
    text.setString("Disparos: 0\nPuntaje: 0");
}

void Counter::update() {
    // Regenera el texto con los valores actuales. El dibujado se hace en draw().
    text.setString("Disparos: " + std::to_string(count) + "\nPuntaje: " + std::to_string(score));
}

void Counter::draw(sf::RenderWindow& window) {
    // Panel en la esquina superior derecha, ajustado al ancho del texto
    // para no superponerse con el HUD del nivel (centrado).
    sf::FloatRect bounds = text.getLocalBounds();
    sf::Vector2f panelSize(bounds.width + kPanelPadX * 2.0f, bounds.height + kPanelPadY * 2.0f);
    // La posicion en x se calcula desde el borde derecho, de modo que el
    // panel queda alineado a la derecha para cualquier cantidad de digitos.
    sf::Vector2f panelPos(kViewWidth - kRightMargin - panelSize.x, 8.0f);

    sf::RectangleShape panel(panelSize);
    panel.setPosition(panelPos);
    panel.setFillColor(sf::Color(15, 15, 20, 150));
    panel.setOutlineColor(sf::Color(90, 90, 100, 150));
    panel.setOutlineThickness(1.0f);
    window.draw(panel);

    text.setPosition(panelPos.x + kPanelPadX - bounds.left, panelPos.y + kPanelPadY - bounds.top);
    window.draw(text);
}

void Counter::increment() {
    ++count;
}

int Counter::getCount() const {
    return count;
}

void Counter::reset() {
    count = 0;
    score = 0;
    update();
}

void Counter::setScore(int newScore) {
    score = newScore;
}
