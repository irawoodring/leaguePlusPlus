// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/audio.cpp
//
// Loads .wav files, and mixes several sounds together.

// Our own header first. See log.cpp for the reason.
#include "services/audio.hpp"

// The SDL library, which finds the loudspeaker on every kind of computer.
#include <SDL3/SDL.h>

// For logError(), which tells the programmer about problems.
#include "platform/log.hpp"

namespace eng {

// A sound in memory. Here are the full details of the type that audio.hpp only
// mentioned.
struct Sound {
    // How to read the numbers: how many there are per second, how many channels
    // (1 for mono, 2 for stereo), and how large each one is.
    SDL_AudioSpec format{};

    // The sound itself, as plain bytes. Because it is a vector, it frees its
    // own memory, and Sound needs no destructor.
    std::vector<Uint8> samples;
};

// A subsystem is one part of SDL. Window started the video part.
Audio::Audio() {
    // "Default playback" is whichever loudspeaker or headphones the player has
    // chosen in their system settings.
    if (SDL_InitSubSystem(SDL_INIT_AUDIO))
        device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);

    // Many computers have no loudspeaker, such as the servers that run tests. A
    // silent game is much better than one that will not start, so we carry on.
    if (!device) {
        logError(std::string("Playing without sound: ") + SDL_GetError());
        return;
    }

    // A VOICE can play one sound at a time, like a singer. With 16 of them, a
    // coin can still ring while the player jumps.
    constexpr int voiceCount = 16;

    // 16-bit numbers, one channel, 44,100 per second: the format our sample
    // sounds use. play() changes it if a sound is different.
    const SDL_AudioSpec format{SDL_AUDIO_S16, 1, 44100};

    // Connect ("bind") each voice to the loudspeaker. SDL then mixes them
    // together for us.
    for (int i = 0; i < voiceCount; ++i) {
        // Creating a voice could fail. Keep it only if both steps worked, and
        // otherwise throw it away.
        SDL_AudioStream* voice = SDL_CreateAudioStream(&format, nullptr);
        if (voice && SDL_BindAudioStream(device, voice)) voices.push_back(voice);
        else SDL_DestroyAudioStream(voice);
    }

    // One more, only for the music. If this fails, there is simply no music.
    musicVoice = SDL_CreateAudioStream(&format, nullptr);
    if (musicVoice && !SDL_BindAudioStream(device, musicVoice)) {
        SDL_DestroyAudioStream(musicVoice);
        musicVoice = nullptr;
    }
}

// Give everything back: first the voices, and then the loudspeaker.
Audio::~Audio() {
    for (SDL_AudioStream* voice : voices) SDL_DestroyAudioStream(voice);
    SDL_DestroyAudioStream(musicVoice);  // Null is fine. SDL checks for us.
    if (device) SDL_CloseAudioDevice(device);
}

// make_shared makes a Sound, and a shared_ptr that owns it.
std::shared_ptr<const Sound> Audio::load(const std::string& path) {
    auto sound = std::make_shared<Sound>();

    // SDL gives back two answers, but a C function can only return one value.
    // So we pass the ADDRESS (&) of our own variables, and SDL fills them in.
    Uint8* data = nullptr;

    // The length of the sound, in bytes.
    Uint32 bytes = 0;

    // "->" reaches a member through a pointer. sound->format means the same as
    // (*sound).format.
    if (!SDL_LoadWAV(path.c_str(), &sound->format, &data, &bytes)) {
        // Say which file it was, and what SDL thinks went wrong.
        logError("Could not load sound " + path + ": " + SDL_GetError());

        // No sound. The caller has to check for this.
        return nullptr;
    }

    // Copy the bytes into our vector, and then free SDL's copy. "data + bytes"
    // is the address just past the end of the list.
    sound->samples.assign(data, data + bytes);
    SDL_free(data);
    return sound;
}

// Look for a voice that has finished its last sound.
void Audio::play(const Sound& sound, float volume) {
    for (SDL_AudioStream* voice : voices) {
        // "continue" skips to the next turn of the loop.
        if (SDL_GetAudioStreamQueued(voice) > 0) continue;  // busy

        // Prepare the voice, and then hand it the whole sound at once. SDL
        // plays it in the background, while the game carries on.
        SDL_SetAudioStreamFormat(voice, &sound.format, nullptr);

        // "Gain" is the technical word for volume.
        SDL_SetAudioStreamGain(voice, volume);
        SDL_PutAudioStreamData(voice, sound.samples.data(), static_cast<int>(sound.samples.size()));

        // "There is no more to come", so SDL plays right to the end of the
        // sound.
        SDL_FlushAudioStream(voice);

        // We have found a voice and used it, so the work is done.
        return;
    }
    // Every voice is busy. Dropping one more sound is rarely noticed.
}

void Audio::playMusic(const Sound& newMusic, float volume) {
    // We compare two ADDRESSES here: is it the very same Sound? If not, throw
    // away what is left of the old piece.
    if (music != &newMusic) {
        stopMusic();
        music = &newMusic;
        if (musicVoice) SDL_SetAudioStreamFormat(musicVoice, &music->format, nullptr);
    }
    if (musicVoice) SDL_SetAudioStreamGain(musicVoice, volume);

    // Hand over the beginning now, and do not wait for the next picture.
    update();
}

void Audio::stopMusic() {
    music = nullptr;

    // Forget everything that is still waiting to be played.
    if (musicVoice) SDL_ClearAudioStream(musicVoice);
}

// The loudspeaker has a volume of its own, on top of the volume of each voice.
// So one line is enough to silence them all.
void Audio::setMuted(bool mute) {
    muted = mute;
    if (device) SDL_SetAudioDeviceGain(device, muted ? 0.0f : 1.0f);
}

// HOW MUSIC REPEATS
// A voice is like a pipe. We pour sound in at one end, and the loudspeaker
// takes it out at the other. If the pipe ever runs dry, there is silence. So we
// look at it often, and when it gets low, we pour in the whole piece once more.
// The next copy follows directly after the last one, and nobody hears a gap.
//
// Video players work in the same way, and call it BUFFERING.
void Audio::update() {
    // An empty piece would never fill the pipe, and the loop below would run
    // for ever.
    if (!musicVoice || !music || music->samples.empty()) return;

    // How many bytes there are in one second of this music: numbers per second,
    // times channels, times the size of a number.
    const SDL_AudioSpec& format = music->format;
    const int second = format.freq * format.channels * static_cast<int>(SDL_AUDIO_BYTESIZE(format.format));

    // Keep at least two seconds in the pipe. Then the music survives a short
    // hiccup, such as loading a level.
    const int size = static_cast<int>(music->samples.size());
    while (SDL_GetAudioStreamQueued(musicVoice) < 2 * second)

        // If SDL refuses, for example because there is no memory left, trying
        // again at once would not help.
        if (!SDL_PutAudioStreamData(musicVoice, music->samples.data(), size)) return;
}

}  // namespace eng
