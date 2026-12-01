#include "Game.h"
#include "Level1.h"
#include "Level2.h"
#include "Level3.h"
#include "Level4.h"
#include "Level5.h"
#include <string>

Game::Game()
    : window(sf::VideoMode(800, 600), "TP Final MAVII"),
      view(sf::FloatRect(0.f, 0.f, 800.f, 600.f)),
      currentLevel(nullptr),
      levelIndex(0),
      totalScore(0),
      state(MENU) {
    // Limite de 60 FPS: la simulacion de Box2D avanza 1/60 de segundo por
    // frame (ver Level::update), por lo que el ritmo debe ser estable.
    window.setFramerateLimit(60);
    window.setView(view);
    menu = new Menu(window);
    counter = new Counter();

    fontLoaded = font.loadFromFile("font.ttf");
    if (fontLoaded) {
        messageText.setFont(font);
        messageText.setCharacterSize(28);
        messageText.setFillColor(sf::Color::White);
        messageText.setLineSpacing(1.3f);
    }
}

void Game::run() {
    // Bucle principal: eventos, actualizacion y dibujado en cada iteracion.
    while (window.isOpen()) {
        processEvents();
        update();
        render();
    }
}

void Game::processEvents() {
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed)
            window.close();
        else if (event.type == sf::Event::Resized)
            // Al cambiar el tamano de la ventana se recalcula la vista.
            applyLetterboxView(event.size.width, event.size.height);
    }
}

// Mantiene la proporcion 4:3 del juego al estirar la ventana, agregando
// franjas negras a los costados o arriba/abajo en lugar de deformar el contenido.
void Game::applyLetterboxView(unsigned int width, unsigned int height) {
    if (width == 0 || height == 0)
        return;

    // Se compara la proporcion de la ventana con la del juego (800x600 =
    // 4:3). Si la ventana es mas ancha quedan franjas a los costados, y si
    // es mas alta quedan franjas arriba y abajo.
    float windowRatio = static_cast<float>(width) / static_cast<float>(height);
    float viewRatio = 800.0f / 600.0f;

    float sizeX = 1.0f, sizeY = 1.0f, posX = 0.0f, posY = 0.0f;

    if (windowRatio > viewRatio) {
        sizeX = viewRatio / windowRatio;
        posX = (1.0f - sizeX) / 2.0f;
    } else {
        sizeY = windowRatio / viewRatio;
        posY = (1.0f - sizeY) / 2.0f;
    }

    // El viewport se expresa como fraccion (0 a 1) de la ventana. El resto
    // de la ventana queda sin dibujar (negro).
    view.setViewport(sf::FloatRect(posX, posY, sizeX, sizeY));
    window.setView(view);
}

void Game::startLevel(int index) {
    // Libera el nivel anterior (su destructor elimina ragdoll y obstaculos).
    delete currentLevel;
    levelIndex = index;

    switch (levelIndex) {
    case 1: currentLevel = new Level1(counter); break;
    case 2: currentLevel = new Level2(counter); break;
    case 3: currentLevel = new Level3(counter); break;
    case 4: currentLevel = new Level4(counter); break;
    case 5: currentLevel = new Level5(counter); break;
    default: currentLevel = nullptr; break;
    }
}

void Game::update() {
    // Cada estado ejecuta su logica y decide la transicion al siguiente.
    switch (state) {
    case MENU:
        if (menu->isStartPressed()) {
            state = PLAYING;
            startLevel(1);  // Arranca en el nivel 1
        }
        break;

    case PLAYING:
        if (currentLevel) {
            currentLevel->update(window);
            // Puntaje mostrado: acumulado de niveles anteriores mas el del
            // nivel en curso.
            int levelScore = currentLevel->getHits() * Level::POINTS_PER_BRICK;
            counter->setScore(totalScore + levelScore);
            counter->update();

            // Se avanza de nivel al alcanzar el puntaje requerido (no es
            // necesario derribar toda la formacion) o si se la derriba entera.
            bool reachedTarget = levelScore >= requiredScoreForLevel(levelIndex);

            if (reachedTarget || currentLevel->isComplete()) {
                // El puntaje del nivel se suma al total recien al finalizarlo,
                // para no contarlo dos veces.
                totalScore += levelScore;
                state = (levelIndex < MAX_LEVEL) ? LEVEL_COMPLETE : GAME_OVER;
            } else if (currentLevel->isFailed()) {
                totalScore += levelScore;
                state = GAME_OVER;
            }
        }
        break;

    case LEVEL_COMPLETE:
        // Espera la confirmacion con ENTER antes de iniciar el siguiente nivel.
        if (window.hasFocus() && sf::Keyboard::isKeyPressed(sf::Keyboard::Enter)) {
            startLevel(levelIndex + 1);
            state = PLAYING;
        }
        break;

    case PAUSED:
        // Logica de pausa
        break;

    case GAME_OVER:
        // Logica de fin de juego
        break;
    }
}

void Game::render() {
    window.clear(sf::Color(30, 30, 40));
    switch (state) {
    case MENU:
        menu->draw(window);
        break;

    case PLAYING:
        if (currentLevel) currentLevel->render(window);
        counter->draw(window);
        break;

    case LEVEL_COMPLETE:
        // Se dibuja el nivel terminado de fondo y encima el cartel de resumen.
        if (currentLevel) currentLevel->render(window);
        counter->draw(window);
        if (fontLoaded) {
            int levelScore = currentLevel ? currentLevel->getHits() * Level::POINTS_PER_BRICK : 0;
            messageText.setString("Nivel " + std::to_string(levelIndex) + " completado!\n"
                + "Puntaje del nivel: " + std::to_string(levelScore) + " / " + std::to_string(requiredScoreForLevel(levelIndex))
                + "\n\nPresiona ENTER para continuar");
            // Texto centrado usando su propio ancho y alto.
            sf::FloatRect bounds = messageText.getLocalBounds();
            messageText.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
            messageText.setPosition(400.0f, 300.0f);

            // Panel de fondo para mejorar la legibilidad sobre la escena.
            sf::RectangleShape panel(sf::Vector2f(bounds.width + 60.0f, bounds.height + 50.0f));
            panel.setOrigin(panel.getSize().x / 2.0f, panel.getSize().y / 2.0f);
            panel.setPosition(400.0f, 300.0f);
            panel.setFillColor(sf::Color(15, 15, 20, 200));
            panel.setOutlineColor(sf::Color(90, 90, 100, 200));
            panel.setOutlineThickness(2.0f);
            window.draw(panel);
            window.draw(messageText);
        }
        break;

    case PAUSED:
        // Renderizar menu de pausa
        break;

    case GAME_OVER:
        if (currentLevel) currentLevel->render(window);
        counter->draw(window);
        if (fontLoaded) {
            // El mensaje depende de si el juego termino por victoria o
            // porque se agotaron los ragdolls en un nivel.
            bool failed = currentLevel && currentLevel->isFailed();
            messageText.setString(failed ? "Sin ragdolls restantes..." : "Juego completado!");
            sf::FloatRect bounds = messageText.getLocalBounds();
            messageText.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
            messageText.setPosition(400.0f, 300.0f);
            window.draw(messageText);
        }
        break;
    }
    window.display();
}
