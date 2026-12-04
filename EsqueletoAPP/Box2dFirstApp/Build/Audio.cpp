#include "Audio.h"

namespace {
    // Cantidad de sonidos que pueden reproducirse al mismo tiempo.
    constexpr size_t kVoices = 16;
    // Volumen (0 a 100) de la musica de fondo.
    constexpr float kMusicVolume = 28.0f;

    // Carpeta de los archivos de audio y nombre de cada efecto, en el mismo
    // orden que el enum Audio::Effect.
    const char* const kAudioDir = "assets/audio/";
    const char* const kEffectFiles[Audio::EFFECT_COUNT] = {
        "shoot.wav",
        "brick_hit.wav",
        "menu_move.wav",
        "menu_select.wav",
        "level_complete.wav",
        "game_over.wav",
        "victory.wav"
    };

    // Volumen de reproduccion (0 a 100) de cada efecto.
    float effectVolume(Audio::Effect effect) {
        switch (effect) {
        case Audio::SHOOT:     return 80.0f;
        case Audio::BRICK_HIT: return 55.0f;
        case Audio::MENU_MOVE: return 40.0f;
        default:               return 70.0f;
        }
    }
}

Audio* Audio::current = nullptr;

Audio::Audio()
    : voices(kVoices), menuMusicLoaded(false), gameMusicLoaded(false), activeMusic(nullptr),
      currentTrack(TRACK_NONE), nextVoice(0), muted(false) {
    // Efectos: cada WAV se carga completo en memoria.
    for (int i = 0; i < EFFECT_COUNT; ++i)
        buffers[i].loadFromFile(std::string(kAudioDir) + kEffectFiles[i]);

    // Musica de fondo: se abre en streaming y se repite en bucle. Queda por
    // debajo de los efectos para no taparlos.
    menuMusicLoaded = menuMusic.openFromFile(std::string(kAudioDir) + "music_menu.wav");
    gameMusicLoaded = gameMusic.openFromFile(std::string(kAudioDir) + "music_game.wav");
    menuMusic.setLoop(true);
    menuMusic.setVolume(kMusicVolume);
    gameMusic.setLoop(true);
    gameMusic.setVolume(kMusicVolume);

    current = this;
}

Audio::~Audio() {
    // Se detienen los sonidos antes de liberar los buffers que usan.
    menuMusic.stop();
    gameMusic.stop();
    for (sf::Sound& voice : voices)
        voice.stop();
    if (current == this)
        current = nullptr;
}

void Audio::playEffect(Effect effect) {
    // Un efecto cuyo archivo no se pudo cargar queda sin muestras: no suena.
    if (buffers[effect].getSampleCount() == 0)
        return;
    sf::Sound& voice = voices[nextVoice];
    nextVoice = (nextVoice + 1) % voices.size();
    voice.setBuffer(buffers[effect]);
    voice.setVolume(effectVolume(effect));
    voice.play();
}

void Audio::applyMusic(Track track, bool paused) {
    if (track != currentTrack) {
        // Cambio de pista: se corta la anterior y se inicia la nueva desde
        // el principio.
        menuMusic.stop();
        gameMusic.stop();
        currentTrack = track;
        activeMusic = nullptr;
        if (track == TRACK_MENU && menuMusicLoaded)
            activeMusic = &menuMusic;
        else if (track == TRACK_GAMEPLAY && gameMusicLoaded)
            activeMusic = &gameMusic;
        if (activeMusic && !paused)
            activeMusic->play();
        return;
    }

    if (!activeMusic)
        return;
    if (paused && activeMusic->getStatus() == sf::Music::Playing)
        activeMusic->pause();
    else if (!paused && activeMusic->getStatus() != sf::Music::Playing)
        activeMusic->play();
}

void Audio::setMusic(Track track, bool paused) {
    if (current)
        current->applyMusic(track, paused);
}

void Audio::play(Effect effect) {
    if (current)
        current->playEffect(effect);
}

void Audio::toggleMute() {
    if (!current)
        return;
    current->muted = !current->muted;
    // El volumen global afecta a todos los sonidos, incluso a los que ya
    // estan sonando.
    sf::Listener::setGlobalVolume(current->muted ? 0.0f : 100.0f);
}

bool Audio::isMuted() {
    return current && current->muted;
}
