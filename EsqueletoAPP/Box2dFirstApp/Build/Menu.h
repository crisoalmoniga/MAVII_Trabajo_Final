#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// Menu de opciones reutilizable: un titulo, una lista de opciones centradas
// y un texto de ayuda opcional. Se navega con las flechas arriba/abajo (o
// W/S) y se confirma con ENTER o ESPACIO; tambien se puede usar el mouse
// (al pasar sobre una opcion se selecciona y el click izquierdo la confirma).
// Game usa una instancia para el menu principal, otra para la pausa y otra
// para el fin de juego.
class Menu {
public:
    Menu(const std::string& title, const std::vector<std::string>& options);

    // Reemplaza el titulo y las opciones (reinicia la seleccion).
    void setContent(const std::string& title, const std::vector<std::string>& options);
    // Cambia el texto de una opcion sin tocar el resto (por ejemplo, para
    // mostrar el valor actual de una opcion que alterna entre varios).
    void setOptionText(size_t index, const std::string& text);
    // Texto pequeno en la parte inferior de la pantalla.
    void setHint(const std::string& hint);
    // Si es true, oscurece toda la pantalla antes de dibujar el menu. Se
    // usa cuando el menu aparece encima de una escena (pausa, fin de juego).
    void setDimBackground(bool dim) { dimBackground = dim; }
    // Vuelve a seleccionar la primera opcion.
    void reset();

    // Procesa un evento de SFML (teclado o mouse) y actualiza la seleccion.
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window);
    // Devuelve el indice de la opcion confirmada desde la ultima consulta, o
    // -1 si no hubo ninguna. Cada confirmacion se devuelve una sola vez.
    int consumeActivated();

    void draw(sf::RenderWindow& window);

private:
    // Indice de la opcion bajo el punto (en coordenadas de la vista), o -1.
    int indexAt(const sf::Vector2f& point) const;
    void applySelectionStyle();

    sf::Font font;
    sf::Text titleText;
    sf::Text hintText;
    std::vector<sf::Text> items;
    int selected;
    int activated;
    bool dimBackground;
};
