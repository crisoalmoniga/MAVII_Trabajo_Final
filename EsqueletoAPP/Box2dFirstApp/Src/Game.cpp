#include "Game.h"
#include "Level1.h"
#include "Level2.h"
#include "Level3.h"
#include "Level4.h"
#include "Level5.h"
#include "Audio.h"
#include "Assets.h"
#include <string>

namespace {
    // Nombre del juego. Se escribe con la secuencia \u00f1 (n con tilde) para
    // que el archivo fuente conserve solo caracteres ASCII.
    const wchar_t* const kGameTitle = L"Bombita Ca\u00f1on";
}

Game::Game()
    : window(sf::VideoMode(800, 600), kGameTitle),
      view(sf::FloatRect(0.f, 0.f, 800.f, 600.f)),
      currentLevel(nullptr),
      levelIndex(0),
      totalScore(0),
      scoreAtLevelStart(0),
      lostGame(false),
      difficulty(NORMAL),
      state(MENU) {
    // Limite de 60 FPS: la simulacion de Box2D avanza 1/60 de segundo por
    // frame (ver Level::update), por lo que el ritmo debe ser estable.
    window.setFramerateLimit(60);
    window.setView(view);

    // Sintetiza los efectos de sonido; el resto de las clases los reproduce
    // con Audio::play().
    audio = new Audio();

    // Carga las texturas (sprites). Se crea despues de la ventana porque
    // las texturas necesitan el contexto grafico de OpenGL.
    assets = new Assets();

    // La segunda opcion alterna el perfil de dificultad cada vez que se
    // confirma; su texto se actualiza en cycleDifficulty().
    mainMenu = new Menu(kGameTitle, { "Jugar", "Dificultad: Normal", "Controles", "Salir" });
    mainMenu->setHint("Flechas o W/S para elegir  -  ENTER o click para confirmar");

    pauseMenu = new Menu("PAUSA", { "Continuar", "Reiniciar nivel", "Menu principal" });
    pauseMenu->setHint("ESC o P para continuar");
    pauseMenu->setDimBackground(true);

    // El contenido del menu de fin de juego se define al llegar a ese estado.
    gameOverMenu = new Menu("Fin del juego", { "Menu principal" });
    gameOverMenu->setDimBackground(true);

    counter = new Counter();

    fontLoaded = font.loadFromFile("font.ttf");
    if (fontLoaded) {
        messageText.setFont(font);
        messageText.setCharacterSize(28);
        messageText.setFillColor(sf::Color::White);
        messageText.setLineSpacing(1.3f);
    }
}

Game::~Game() {
    delete currentLevel;
    delete mainMenu;
    delete pauseMenu;
    delete gameOverMenu;
    delete counter;
    delete audio;
    delete assets;
}

void Game::run() {
    // Bucle principal: eventos, actualizacion y dibujado en cada iteracion.
    while (window.isOpen()) {
        processEvents();
        update();
        updateMusic();
        render();
    }
}

void Game::updateMusic() {
    switch (state) {
    case MENU:
    case CONTROLS:
        Audio::setMusic(Audio::TRACK_MENU, false);
        break;
    case PLAYING:
        Audio::setMusic(Audio::TRACK_GAMEPLAY, false);
        break;
    case PAUSED:
        Audio::setMusic(Audio::TRACK_GAMEPLAY, true);
        break;
    default:
        Audio::setMusic(Audio::TRACK_NONE, false);
        break;
    }
}

Menu* Game::activeMenu() {
    switch (state) {
    case MENU:      return mainMenu;
    case PAUSED:    return pauseMenu;
    case GAME_OVER: return gameOverMenu;
    default:        return nullptr;
    }
}

void Game::processEvents() {
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window.close();
            continue;
        }
        if (event.type == sf::Event::Resized) {
            // Al cambiar el tamano de la ventana se recalcula la vista.
            applyLetterboxView(event.size.width, event.size.height);
            continue;
        }
        // Si la ventana pierde el foco durante la partida se pausa sola.
        if (event.type == sf::Event::LostFocus) {
            if (state == PLAYING)
                pauseGame();
            continue;
        }

        const bool keyPressed = event.type == sf::Event::KeyPressed;
        const bool leftClick = event.type == sf::Event::MouseButtonPressed &&
                               event.mouseButton.button == sf::Mouse::Left;

        // La tecla M silencia o reactiva el sonido en cualquier estado.
        if (keyPressed && event.key.code == sf::Keyboard::M) {
            Audio::toggleMute();
            continue;
        }

        switch (state) {
        case MENU:
        case GAME_OVER: {
            Menu* menu = activeMenu();
            menu->handleEvent(event, window);
            handleMenuChoice(menu->consumeActivated());
            break;
        }

        case PAUSED: {
            // ESC o P reanudan sin pasar por el menu.
            if (keyPressed && (event.key.code == sf::Keyboard::Escape || event.key.code == sf::Keyboard::P)) {
                resumeGame();
                break;
            }
            pauseMenu->handleEvent(event, window);
            handleMenuChoice(pauseMenu->consumeActivated());
            break;
        }

        case CONTROLS:
            if (leftClick || (keyPressed && (event.key.code == sf::Keyboard::Escape ||
                                              event.key.code == sf::Keyboard::Return ||
                                              event.key.code == sf::Keyboard::Space ||
                                              event.key.code == sf::Keyboard::BackSpace)))
                goToMainMenu();
            break;

        case PLAYING:
            if (keyPressed && (event.key.code == sf::Keyboard::Escape || event.key.code == sf::Keyboard::P))
                pauseGame();
            break;

        case LEVEL_COMPLETE:
            // ENTER o click inician el siguiente nivel.
            if (leftClick || (keyPressed && event.key.code == sf::Keyboard::Return)) {
                startLevel(levelIndex + 1);
                state = PLAYING;
            }
            break;
        }
    }
}

void Game::handleMenuChoice(int choice) {
    if (choice < 0)
        return;

    switch (state) {
    case MENU:
        if (choice == 0)
            startNewGame();
        else if (choice == 1)
            cycleDifficulty();
        else if (choice == 2)
            state = CONTROLS;
        else
            window.close();
        break;

    case PAUSED:
        if (choice == 0) {
            resumeGame();
        } else if (choice == 1) {
            // Reinicia el nivel actual; el puntaje acumulado no cambia
            // porque el del nivel en curso todavia no se habia sumado.
            startLevel(levelIndex);
            state = PLAYING;
        } else {
            goToMainMenu();
        }
        break;

    case GAME_OVER:
        if (choice == 0) {
            if (lostGame) {
                // Reintenta el nivel en el que se perdio, descartando lo
                // sumado durante el intento fallido.
                totalScore = scoreAtLevelStart;
                startLevel(levelIndex);
                state = PLAYING;
            } else {
                startNewGame();
            }
        } else {
            goToMainMenu();
        }
        break;

    default:
        break;
    }
}

int Game::scoreStep() const {
    switch (difficulty) {
    case EASY: return 100;
    case HARD: return 300;
    default:   return 200;
    }
}

const char* Game::difficultyName() const {
    switch (difficulty) {
    case EASY: return "Facil";
    case HARD: return "Dificil";
    default:   return "Normal";
    }
}

void Game::cycleDifficulty() {
    difficulty = static_cast<Difficulty>((static_cast<int>(difficulty) + 1) % 3);
    mainMenu->setOptionText(1, std::string("Dificultad: ") + difficultyName());
}

void Game::startNewGame() {
    totalScore = 0;
    counter->reset();
    startLevel(1);
    state = PLAYING;
}

void Game::goToMainMenu() {
    state = MENU;
    mainMenu->reset();
}

void Game::pauseGame() {
    state = PAUSED;
    pauseMenu->reset();
    pauseMenu->setHint(std::string("ESC o P para continuar  -  Dificultad: ") + difficultyName());
}

void Game::resumeGame() {
    state = PLAYING;
    // El click usado para elegir "Continuar" no debe disparar el canon.
    if (currentLevel)
        currentLevel->lockFire();
}

void Game::enterGameOver(bool lost) {
    lostGame = lost;
    if (lost)
        gameOverMenu->setContent("Sin Bombitas restantes", { "Reintentar nivel", "Menu principal" });
    else
        gameOverMenu->setContent("Juego completado!", { "Jugar de nuevo", "Menu principal" });
    gameOverMenu->setHint("Puntaje total: " + std::to_string(totalScore));
    state = GAME_OVER;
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
    scoreAtLevelStart = totalScore;

    switch (levelIndex) {
    case 1: currentLevel = new Level1(counter, requiredScoreForLevel(1)); break;
    case 2: currentLevel = new Level2(counter, requiredScoreForLevel(2)); break;
    case 3: currentLevel = new Level3(counter, requiredScoreForLevel(3)); break;
    case 4: currentLevel = new Level4(counter, requiredScoreForLevel(4)); break;
    case 5: currentLevel = new Level5(counter, requiredScoreForLevel(5)); break;
    default: currentLevel = nullptr; break;
    }
}

void Game::update() {
    // Solo la partida en curso necesita actualizacion por frame; el resto
    // de los estados se resuelve con los eventos (ver processEvents). En
    // pausa no se llama a Level::update, por lo que la simulacion se detiene.
    if (state != PLAYING || !currentLevel)
        return;

    currentLevel->update(window);
    // Puntaje mostrado: acumulado de niveles anteriores mas el del nivel
    // en curso.
    int levelScore = currentLevel->getHits() * Level::POINTS_PER_BRICK;
    counter->setScore(totalScore + levelScore);
    counter->update();

    // Se avanza de nivel al alcanzar el puntaje requerido (no es necesario
    // derribar toda la formacion) o si se la derriba entera.
    bool reachedTarget = levelScore >= requiredScoreForLevel(levelIndex);

    if (reachedTarget || currentLevel->isComplete()) {
        // El puntaje del nivel se suma al total recien al finalizarlo,
        // para no contarlo dos veces.
        totalScore += levelScore;
        if (levelIndex < MAX_LEVEL) {
            state = LEVEL_COMPLETE;
            Audio::play(Audio::LEVEL_COMPLETE);
        } else {
            enterGameOver(false);
            Audio::play(Audio::VICTORY);
        }
    } else if (currentLevel->isFailed()) {
        totalScore += levelScore;
        enterGameOver(true);
        Audio::play(Audio::GAME_OVER);
    }
}

void Game::drawControls() {
    if (!fontLoaded)
        return;

    sf::Text title("Controles", font, 44);
    title.setFillColor(sf::Color::White);
    title.setOutlineColor(sf::Color(20, 20, 25));
    title.setOutlineThickness(3.0f);
    sf::FloatRect tb = title.getLocalBounds();
    title.setOrigin(tb.left + tb.width / 2.0f, tb.top + tb.height / 2.0f);
    title.setPosition(400.0f, 90.0f);
    window.draw(title);

    sf::Text body(
        "Mouse: apuntar el canon\n"
        "Distancia al canon: fuerza del disparo\n"
        "Click izquierdo o ESPACIO: disparar\n"
        "ESC o P: pausa\n"
        "M: silenciar o activar el sonido\n"
        "Flechas o W/S y ENTER: moverse por los menus\n"
        "\n"
        "Objetivo: derribar ladrillos para llegar\n"
        "al puntaje de cada nivel.\n"
        "Tenes 5 Bombitas por nivel.\n"
        "La dificultad (menu principal) cambia\n"
        "el puntaje pedido.",
        font, 17);
    body.setFillColor(sf::Color(225, 225, 230));
    body.setLineSpacing(1.15f);
    sf::FloatRect bb = body.getLocalBounds();
    body.setOrigin(bb.left + bb.width / 2.0f, bb.top + bb.height / 2.0f);
    // Si el texto es mas ancho que el area disponible, se reduce para que
    // no se corte en los bordes de la ventana.
    const float maxWidth = 740.0f;
    if (bb.width > maxWidth)
        body.setScale(maxWidth / bb.width, maxWidth / bb.width);
    body.setPosition(400.0f, 305.0f);
    window.draw(body);

    sf::Text hint("ESC o ENTER para volver", font, 16);
    hint.setFillColor(sf::Color(150, 150, 160));
    sf::FloatRect hb = hint.getLocalBounds();
    hint.setOrigin(hb.left + hb.width / 2.0f, hb.top + hb.height / 2.0f);
    hint.setPosition(400.0f, 565.0f);
    window.draw(hint);
}

void Game::render() {
    window.clear(sf::Color(30, 30, 40));
    // Fondo de 800 x 600 detras de todos los estados (menus y juego).
    Assets::drawRegion(window, Assets::BACKGROUND, sf::Vector2f(0.0f, 0.0f), sf::Vector2f(800.0f, 600.0f));
    Level::renderScenery(window);
    switch (state) {
    case MENU:
        mainMenu->draw(window);
        break;

    case CONTROLS:
        drawControls();
        break;

    case PLAYING:
        if (currentLevel) currentLevel->render(window);
        counter->draw(window);
        break;

    case PAUSED:
        // Se dibuja la partida congelada y encima el menu de pausa.
        if (currentLevel) currentLevel->render(window);
        counter->draw(window);
        pauseMenu->draw(window);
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

    case GAME_OVER:
        if (currentLevel) currentLevel->render(window);
        counter->draw(window);
        gameOverMenu->draw(window);
        break;
    }
    window.display();
}
