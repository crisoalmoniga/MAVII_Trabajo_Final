#pragma once
#include <SFML/Audio.hpp>
#include <vector>

// Efectos de sonido del juego. No usa archivos de audio: cada efecto se
// sintetiza al iniciar (ondas senoidales y ruido) y se guarda en un
// sf::SoundBuffer. La reproduccion se hace con un grupo de sf::Sound que se
// reutilizan por turnos, de modo que varios sonidos pueden sonar a la vez.
class Audio {
public:
    enum Effect {
        SHOOT,           // disparo del canon
        BRICK_HIT,       // el Bombita golpea un ladrillo
        MENU_MOVE,       // cambio de opcion en un menu
        MENU_SELECT,     // confirmacion de una opcion
        LEVEL_COMPLETE,  // nivel superado
        GAME_OVER,       // sin Bombitas restantes
        VICTORY,         // juego completado
        EFFECT_COUNT
    };

    Audio();
    ~Audio();

    // Reproduce un efecto. Es estatica para poder invocarla desde cualquier
    // clase sin pasar el objeto; no hace nada si todavia no hay un Audio
    // creado (Game lo crea al iniciar y lo destruye al cerrar).
    static void play(Effect effect);
    // Silencia o reactiva todo el sonido (tecla M).
    static void toggleMute();
    static bool isMuted();

private:
    void playEffect(Effect effect);

    // Instancia activa, usada por las funciones estaticas.
    static Audio* current;

    sf::SoundBuffer buffers[EFFECT_COUNT];
    // Grupo de reproductores. Se declara despues de los buffers para que se
    // destruyan antes que ellos.
    std::vector<sf::Sound> voices;
    size_t nextVoice;
    bool muted;
};
