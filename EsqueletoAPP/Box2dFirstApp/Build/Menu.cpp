#include "Menu.h"
#include "Audio.h"

namespace {
    // Dimensiones de la vista logica del juego.
    constexpr float kViewWidth = 800.0f;
    constexpr float kViewHeight = 600.0f;
    constexpr float kTitleY = 150.0f;
    // Ancho maximo del titulo, con margen a los costados de la pantalla.
    constexpr float kMaxTitleWidth = 720.0f;
    constexpr float kFirstItemY = 290.0f;
    constexpr float kItemSpacing = 58.0f;
    // Margen extra alrededor de cada opcion para facilitar el click.
    constexpr float kHitPadX = 40.0f;
    constexpr float kHitPadY = 10.0f;

    const sf::Color kNormalColor(200, 200, 205);
    const sf::Color kSelectedColor(255, 205, 80);

    // Centra el origen del texto en su propio ancho y alto (getLocalBounds),
    // de modo que setPosition(400, y) lo ubique en el centro horizontal de
    // la pantalla sin importar su longitud.
    void centerOrigin(sf::Text& text) {
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
    }
}

Menu::Menu(const sf::String& title, const std::vector<std::string>& options)
    : selected(0), activated(-1), dimBackground(false) {
    font.loadFromFile("font.ttf");

    hintText.setFont(font);
    hintText.setCharacterSize(15);
    hintText.setFillColor(sf::Color(150, 150, 160));

    setContent(title, options);
}

void Menu::setContent(const sf::String& title, const std::vector<std::string>& options) {
    // Titulo con contorno oscuro para que resalte sobre cualquier fondo.
    titleText.setFont(font);
    titleText.setString(title);
    titleText.setCharacterSize(52);
    titleText.setFillColor(sf::Color::White);
    titleText.setOutlineColor(sf::Color(20, 20, 25));
    titleText.setOutlineThickness(3.0f);
    centerOrigin(titleText);
    titleText.setPosition(kViewWidth / 2.0f, kTitleY);
    // Los titulos largos se reducen para que entren en la pantalla.
    titleText.setScale(1.0f, 1.0f);
    float titleWidth = titleText.getLocalBounds().width;
    if (titleWidth > kMaxTitleWidth) {
        float factor = kMaxTitleWidth / titleWidth;
        titleText.setScale(factor, factor);
    }

    // Una sf::Text por opcion, apiladas verticalmente y centradas.
    items.clear();
    for (size_t i = 0; i < options.size(); ++i) {
        sf::Text item;
        item.setFont(font);
        item.setString(options[i]);
        item.setCharacterSize(28);
        item.setOutlineColor(sf::Color(20, 20, 25));
        item.setOutlineThickness(2.0f);
        centerOrigin(item);
        item.setPosition(kViewWidth / 2.0f, kFirstItemY + kItemSpacing * static_cast<float>(i));
        items.push_back(item);
    }

    reset();
}

void Menu::setOptionText(size_t index, const std::string& text) {
    if (index >= items.size())
        return;
    items[index].setString(text);
    // La posicion se conserva; solo se vuelve a centrar el origen porque el
    // ancho del texto cambio.
    centerOrigin(items[index]);
}

void Menu::setHint(const std::string& hint) {
    hintText.setString(hint);
    centerOrigin(hintText);
    hintText.setPosition(kViewWidth / 2.0f, kViewHeight - 52.0f);
}

void Menu::reset() {
    selected = 0;
    activated = -1;
    applySelectionStyle();
}

void Menu::applySelectionStyle() {
    // La opcion seleccionada se resalta con otro color y un leve aumento de tamano.
    for (size_t i = 0; i < items.size(); ++i) {
        bool isSelected = static_cast<int>(i) == selected;
        items[i].setFillColor(isSelected ? kSelectedColor : kNormalColor);
        items[i].setScale(isSelected ? 1.12f : 1.0f, isSelected ? 1.12f : 1.0f);
    }
}

int Menu::indexAt(const sf::Vector2f& point) const {
    for (size_t i = 0; i < items.size(); ++i) {
        sf::FloatRect box = items[i].getGlobalBounds();
        box.left -= kHitPadX;
        box.width += kHitPadX * 2.0f;
        box.top -= kHitPadY;
        box.height += kHitPadY * 2.0f;
        if (box.contains(point))
            return static_cast<int>(i);
    }
    return -1;
}

void Menu::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (items.empty())
        return;

    const int count = static_cast<int>(items.size());

    if (event.type == sf::Event::KeyPressed) {
        switch (event.key.code) {
        case sf::Keyboard::Up:
        case sf::Keyboard::W:
            selected = (selected + count - 1) % count;
            applySelectionStyle();
            Audio::play(Audio::MENU_MOVE);
            break;
        case sf::Keyboard::Down:
        case sf::Keyboard::S:
            selected = (selected + 1) % count;
            applySelectionStyle();
            Audio::play(Audio::MENU_MOVE);
            break;
        case sf::Keyboard::Return:
        case sf::Keyboard::Space:
            activated = selected;
            Audio::play(Audio::MENU_SELECT);
            break;
        default:
            break;
        }
    } else if (event.type == sf::Event::MouseMoved) {
        // Las coordenadas del evento estan en pixeles de la ventana; se
        // convierten a coordenadas de la vista (tiene en cuenta el letterbox).
        sf::Vector2f point = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
        int hit = indexAt(point);
        if (hit >= 0 && hit != selected) {
            selected = hit;
            applySelectionStyle();
            Audio::play(Audio::MENU_MOVE);
        }
    } else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2f point = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
        int hit = indexAt(point);
        if (hit >= 0) {
            selected = hit;
            applySelectionStyle();
            activated = hit;
            Audio::play(Audio::MENU_SELECT);
        }
    }
}

int Menu::consumeActivated() {
    int result = activated;
    activated = -1;
    return result;
}

void Menu::draw(sf::RenderWindow& window) {
    if (dimBackground) {
        sf::RectangleShape dim(sf::Vector2f(kViewWidth, kViewHeight));
        dim.setFillColor(sf::Color(0, 0, 0, 150));
        window.draw(dim);
    }

    window.draw(titleText);
    for (const sf::Text& item : items)
        window.draw(item);
    if (!hintText.getString().isEmpty())
        window.draw(hintText);
}
