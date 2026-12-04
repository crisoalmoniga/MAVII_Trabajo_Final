#pragma once
#include <SFML/Audio.hpp>
#include <vector>

// Sonido del juego. No usa archivos de audio: los efectos y la musica se
// sintetizan al iniciar (ondas senoidales y ruido; la musica se compone en
// MusicSynth) y se guardan en sf::SoundBuffer. La reproduccion se hace con un grupo de sf::Sound que se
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

    // Pistas de musica de fondo (se reproducen en bucle).
    enum Track {
        TRACK_NONE,      // sin musica (por ejemplo durante los jingles)
        TRACK_MENU,      // menu principal y pantalla de controles
        TRACK_GAMEPLAY   // partida (y pausa)
    };

    Audio();
    ~Audio();

    // Elige la pista que debe sonar. Solo reinicia la musica cuando la pista
    // cambia; con la misma pista, paused=true la detiene en el punto actual
    // y paused=false la continua. Se invoca en cada frame desde Game.
    static void setMusic(Track track, bool paused);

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

    void applyMusic(Track track, bool paused);

    sf::SoundBuffer buffers[EFFECT_COUNT];
    sf::SoundBuffer menuMusic;
    sf::SoundBuffer gameMusic;
    // Grupo de reproductores. Se declara despues de los buffers para que se
    // destruyan antes que ellos.
    std::vector<sf::Sound> voices;
    // Reproductor dedicado a la musica de fondo.
    sf::Sound musicVoice;
    Track currentTrack;
    size_t nextVoice;
    bool muted;
};
