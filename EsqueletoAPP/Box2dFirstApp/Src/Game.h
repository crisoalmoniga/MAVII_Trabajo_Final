#pragma once
#include <SFML/Graphics.hpp>
#include "Level.h"
#include "Menu.h"
#include "Counter.h"



// Clase principal. Gestiona la ventana, el bucle del juego y una maquina de
// estados (menu, controles, juego, pausa, nivel completado y fin de juego).
// La fisica y la construccion de cada nivel estan delegadas en Level y sus
// subclases Level1..Level5.
class Game {
public:
    Game();
    ~Game();
    // Bucle principal: mientras la ventana este abierta procesa eventos,
    // actualiza el estado y dibuja.
    void run();

private:
    // Estados del juego.
    //  MENU           menu principal (Jugar, Controles, Salir)
    //  CONTROLS       pantalla de controles
    //  PLAYING        partida en curso
    //  PAUSED         partida detenida con el menu de pausa
    //  LEVEL_COMPLETE cartel de nivel superado, espera ENTER
    //  GAME_OVER      fin de juego (victoria o derrota) con su menu
    enum GameState { MENU, CONTROLS, PLAYING, PAUSED, LEVEL_COMPLETE, GAME_OVER };

    void processEvents();
    void update();
    void render();

    // Destruye el nivel actual (si existe) y crea el nivel indicado (1 a 5).
    void startLevel(int index);
    // Reinicia puntaje y contadores y arranca desde el nivel 1.
    void startNewGame();
    void goToMainMenu();
    void pauseGame();
    void resumeGame();
    // Pasa al estado GAME_OVER configurando el menu segun el resultado.
    void enterGameOver(bool lost);

    // Menu que recibe los eventos en el estado actual (nullptr si ninguno).
    Menu* activeMenu();
    // Ejecuta la accion de la opcion elegida en el menu del estado actual.
    void handleMenuChoice(int choice);

    void drawControls();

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
    Menu* mainMenu;
    Menu* pauseMenu;
    Menu* gameOverMenu;
    Counter* counter;
    int levelIndex;
    // Puntaje acumulado de los niveles ya finalizados (no incluye el nivel
    // en curso).
    int totalScore;
    // Puntaje acumulado al iniciar el nivel actual; permite reintentarlo
    // sin conservar lo obtenido en el intento fallido.
    int scoreAtLevelStart;
    // Resultado del fin de juego: true si se perdio, false si se gano.
    bool lostGame;

    static constexpr int SCORE_STEP = 200;
    static constexpr int MAX_LEVEL = 5;

    sf::Font font;
    bool fontLoaded;
    // Texto del cartel de nivel completado.
    sf::Text messageText;

    GameState state;
};
