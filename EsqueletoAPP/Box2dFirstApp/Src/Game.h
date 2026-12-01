#pragma once
#include <SFML/Graphics.hpp>
#include "Level.h"
#include "Menu.h"
#include "Counter.h"



// Clase principal. Gestiona la ventana, el bucle del juego y una maquina de
// estados (MENU -> PLAYING -> LEVEL_COMPLETE -> ... -> GAME_OVER). La
// fisica y la construccion de cada nivel estan delegadas en Level y sus
// subclases Level1..Level5.
class Game {
public:
    Game();
    // Bucle principal: mientras la ventana este abierta procesa eventos,
    // actualiza el estado y dibuja.
    void run();

private:
    void processEvents();
    void update();
    void render();
    // Destruye el nivel actual (si existe) y crea el nivel indicado (1 a 5).
    void startLevel(int index);
    // Recalcula la vista para conservar la proporcion 4:3 cuando se cambia
    // el tamano de la ventana, en lugar de deformar el contenido.
    void applyLetterboxView(unsigned int width, unsigned int height);
    // Puntaje que debe obtenerse dentro de un nivel para avanzar al
    // siguiente: 200, 400, 600, 800 y 1000 para los niveles 1 a 5.
    int requiredScoreForLevel(int level) const { return SCORE_STEP * level; }

    sf::RenderWindow window;
    // Vista logica de 800x600. Todo se dibuja en estas coordenadas sin
    // importar el tamano real de la ventana.
    sf::View view;
    Level* currentLevel;
    Menu* menu;
    Counter* counter;
    int levelIndex;
    // Puntaje acumulado de los niveles ya finalizados (no incluye el nivel
    // en curso).
    int totalScore;

    static constexpr int SCORE_STEP = 200;
    static constexpr int MAX_LEVEL = 5;

    sf::Font font;
    bool fontLoaded;
    // Texto de los carteles de nivel completado y de fin de juego.
    sf::Text messageText;

    // Estados del juego. PAUSED proviene del esqueleto original y no tiene
    // pantalla implementada.
    enum GameState { MENU, PLAYING, PAUSED, LEVEL_COMPLETE, GAME_OVER };
    GameState state;
};
