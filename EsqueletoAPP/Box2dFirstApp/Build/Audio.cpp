#include "Audio.h"
#include "MusicSynth.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {
    constexpr unsigned kSampleRate = 44100;
    constexpr float kPi = 3.14159265f;
    // Cantidad de sonidos que pueden reproducirse al mismo tiempo.
    constexpr size_t kVoices = 16;
    // Volumen (0 a 100) de la musica de fondo.
    constexpr float kMusicVolume = 28.0f;

    typedef std::vector<sf::Int16> Samples;

    // Agrega una nota senoidal de frecuencia fija. La envolvente sube
    // rapido y decae hasta cero para evitar chasquidos al inicio y al final.
    void addTone(Samples& out, float freq, float seconds, float volume) {
        const size_t count = static_cast<size_t>(seconds * kSampleRate);
        for (size_t i = 0; i < count; ++i) {
            float t = static_cast<float>(i) / kSampleRate;
            float progress = static_cast<float>(i) / static_cast<float>(count);
            float attack = std::min(1.0f, t / 0.005f);
            float envelope = attack * (1.0f - progress);
            float value = std::sin(2.0f * kPi * freq * t) * envelope * volume;
            out.push_back(static_cast<sf::Int16>(value * 32767.0f));
        }
    }

    // Silencio de duracion dada, para separar notas.
    void addSilence(Samples& out, float seconds) {
        out.insert(out.end(), static_cast<size_t>(seconds * kSampleRate), 0);
    }

    // Tono cuya frecuencia baja (o sube) de startFreq a endFreq, mezclado
    // con ruido que decae rapido. Con noiseAmount alto suena a golpe o
    // explosion; con 0 es un tono puro.
    Samples makeSweep(float startFreq, float endFreq, float seconds, float noiseAmount, float volume) {
        Samples out;
        const size_t count = static_cast<size_t>(seconds * kSampleRate);
        float phase = 0.0f;
        for (size_t i = 0; i < count; ++i) {
            float progress = static_cast<float>(i) / static_cast<float>(count);
            float freq = startFreq + (endFreq - startFreq) * progress;
            phase += 2.0f * kPi * freq / kSampleRate;
            float envelope = std::pow(1.0f - progress, 2.0f);
            float noise = (static_cast<float>(std::rand()) / RAND_MAX) * 2.0f - 1.0f;
            float value = (std::sin(phase) * (1.0f - noiseAmount) + noise * noiseAmount) * envelope * volume;
            out.push_back(static_cast<sf::Int16>(value * 32767.0f));
        }
        return out;
    }

    // Serie de notas consecutivas (arpegio o melodia corta).
    Samples makeMelody(const std::vector<float>& freqs, float noteSeconds, float volume) {
        Samples out;
        for (float freq : freqs) {
            addTone(out, freq, noteSeconds, volume);
            addSilence(out, 0.02f);
        }
        return out;
    }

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

Audio::Audio() : voices(kVoices), currentTrack(TRACK_NONE), nextVoice(0), muted(false) {
    // Disparo: golpe grave con barrido hacia abajo y algo de ruido.
    Samples shoot = makeSweep(180.0f, 40.0f, 0.35f, 0.45f, 0.9f);
    buffers[SHOOT].loadFromSamples(shoot.data(), shoot.size(), 1, kSampleRate);

    // Golpe seco corto, mayormente ruido.
    Samples hit = makeSweep(220.0f, 90.0f, 0.14f, 0.7f, 0.7f);
    buffers[BRICK_HIT].loadFromSamples(hit.data(), hit.size(), 1, kSampleRate);

    // Menus: un "bip" corto al moverse y uno mas agudo al confirmar.
    Samples move;
    addTone(move, 660.0f, 0.05f, 0.5f);
    buffers[MENU_MOVE].loadFromSamples(move.data(), move.size(), 1, kSampleRate);

    Samples select;
    addTone(select, 880.0f, 0.06f, 0.5f);
    addTone(select, 1175.0f, 0.09f, 0.5f);
    buffers[MENU_SELECT].loadFromSamples(select.data(), select.size(), 1, kSampleRate);

    // Nivel superado: arpegio ascendente (do, mi, sol, do agudo).
    Samples complete = makeMelody({ 523.25f, 659.25f, 783.99f, 1046.5f }, 0.12f, 0.5f);
    buffers[LEVEL_COMPLETE].loadFromSamples(complete.data(), complete.size(), 1, kSampleRate);

    // Fin de juego perdido: notas descendentes y graves.
    Samples over = makeMelody({ 392.0f, 329.63f, 261.63f, 196.0f }, 0.2f, 0.5f);
    buffers[GAME_OVER].loadFromSamples(over.data(), over.size(), 1, kSampleRate);

    // Victoria: melodia mas larga y ascendente.
    Samples victory = makeMelody({ 523.25f, 659.25f, 783.99f, 659.25f, 783.99f, 1046.5f, 1318.5f }, 0.14f, 0.5f);
    buffers[VICTORY].loadFromSamples(victory.data(), victory.size(), 1, kSampleRate);

    // Musica de fondo (ver MusicSynth). Se reproduce en bucle.
    std::vector<sf::Int16> menuSamples = MusicSynth::makeMenuTrack();
    menuMusic.loadFromSamples(menuSamples.data(), menuSamples.size(), 1, MusicSynth::SAMPLE_RATE);
    std::vector<sf::Int16> gameSamples = MusicSynth::makeGameplayTrack();
    gameMusic.loadFromSamples(gameSamples.data(), gameSamples.size(), 1, MusicSynth::SAMPLE_RATE);
    musicVoice.setLoop(true);
    // La musica queda por debajo de los efectos para no taparlos.
    musicVoice.setVolume(kMusicVolume);

    current = this;
}

Audio::~Audio() {
    // Se detienen los sonidos antes de liberar los buffers que usan.
    musicVoice.stop();
    for (sf::Sound& voice : voices)
        voice.stop();
    if (current == this)
        current = nullptr;
}

void Audio::playEffect(Effect effect) {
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
        musicVoice.stop();
        currentTrack = track;
        if (track == TRACK_NONE)
            return;
        musicVoice.setBuffer(track == TRACK_MENU ? menuMusic : gameMusic);
        if (!paused)
            musicVoice.play();
        else
            musicVoice.pause();
        return;
    }

    if (track == TRACK_NONE)
        return;
    if (paused && musicVoice.getStatus() == sf::Sound::Playing)
        musicVoice.pause();
    else if (!paused && musicVoice.getStatus() != sf::Sound::Playing)
        musicVoice.play();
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
