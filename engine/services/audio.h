// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/audio.h
//
// Plays sound effects and music.
//
// Digital sound is a long list of numbers. Each number says where the cone of
// the loudspeaker should be at one moment, and there are 44,100 of them for
// every second. A .wav file is little more than that list.

#ifndef LEAGUE_ENGINE_SERVICES_AUDIO_H_
#define LEAGUE_ENGINE_SERVICES_AUDIO_H_
#include <SDL3/SDL.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace league {

// One loaded sound, kept in memory.
struct Sound {
    // How to read the numbers: how many there are per second, how many channels
    // (1 for mono, 2 for stereo), and how large each one is.
    SDL_AudioSpec format{};

    // The sound itself, as plain bytes. Because it is a vector, it frees its
    // own memory, and Sound needs no destructor.
    std::vector<uint8_t> samples;
};

// Plays short sounds, and one piece of music. If the computer has no audio
// device, it stays silent, and everything else still works. Example:
//
//     const auto coin = audio.load("coin.wav");
//     if (coin) audio.play(*coin);
//
// It opens the loudspeaker in the constructor, and closes it in the destructor.
// That is the same ownership pattern as Window.
class Audio {
public:
    // Opens the loudspeaker. If there is none, it logs that, and stays silent.
    Audio();

    // Closes the loudspeaker.
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    // Loads a .wav file. Returns null if that fails, and logs the reason.
    //
    // A std::shared_ptr is an owner that can be shared. The sound is deleted
    // when the last owner lets go. We prefer unique_ptr, but that one needs to
    // know the full type in order to delete it, and a shared_ptr works without.
    // "const" means that nobody can change the sound once it is loaded.
    std::shared_ptr<const Sound> load(const std::string& wavPath);

    // Starts playing a sound, and returns at once, without waiting for it to
    // end. Volume 1 is normal, and 0 is silent.
    void play(const Sound& sound, float volume = 1);

    // Plays a piece of music, and repeats it until you stop it. There is only
    // one piece at a time, so a new one replaces the old one. If this one is
    // already playing, it carries on, and only its volume changes. So it is
    // safe to call this at the beginning of every level.
    //
    // The music must exist for as long as it plays. Whatever comes from Assets
    // does.
    void playMusic(const Sound& music, float volume = 1);

    // Stops the music. Does nothing if there is none.
    void stopMusic();

    // Returns the music that is playing now, or null if there is none.
    const Sound* current_music() const { return music; }

    // Switches all sound off, or on again. Everything carries on silently, so
    // the music is in the right place when it comes back.
    void set_muted(bool mute);
    bool muted() const { return muted_; }

    // Keeps the music going. The engine calls this once per picture. Games do
    // not need to.
    void update();

private:
    // SDL's number for the loudspeaker. Zero means that we have none.
    SDL_AudioDeviceID device = 0;

    // Each voice plays one sound at a time. This is a list, so that several
    // sounds can be heard at once.
    std::vector<SDL_AudioStream*> voices;

    // A voice of its own for the music, so that it never has to wait for a
    // free one. And the piece that it repeats, which belongs to somebody else.
    SDL_AudioStream* musicVoice = nullptr;
    const Sound* music = nullptr;
    bool muted_ = false;
};

}  // namespace league

#endif  // LEAGUE_ENGINE_SERVICES_AUDIO_H_
