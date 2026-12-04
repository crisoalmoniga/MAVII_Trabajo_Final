#pragma once
#include <SFML/Audio.hpp>
#include <vector>

// Sonido del juego. Los efectos y la musica son archivos WAV de la carpeta
// assets/audio (se buscan en el directorio de trabajo, igual que las
// texturas). Los efectos se cargan en sf::SoundBuffer y se reproducen con un
// grupo de sf::Sound que se reutilizan por turnos, de modo que varios
// sonidos pueden sonar a la vez. La musica se lee en streaming con sf::Music.
// Si falta un archivo, ese sonido simplemente no suena.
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
    void applyMusic(Track track, bool paused);

    // Instancia activa, usada por las funciones estaticas.
    static Audio* current;

    sf::SoundBuffer buffers[EFFECT_COUNT];
    // Grupo de reproductores. Se declara despues de los buffers para que se
    // destruyan antes que ellos.
    std::vector<sf::Sound> voices;
    // Musica de fondo (streaming desde archivo) y la pista en uso.
    sf::Music menuMusic;
    sf::Music gameMusic;
    bool menuMusicLoaded;
    bool gameMusicLoaded;
    sf::Music* activeMusic;
    Track currentTrack;
    size_t nextVoice;
    bool muted;
};
