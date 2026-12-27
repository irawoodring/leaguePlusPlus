// audio.hpp: plays sound effects.
//
// Digital sound is a long list of numbers. Each number says where the
// cone of the loudspeaker should be at one moment, and there are 44,100
// of them for every second. A .wav file is little more than that list.

#pragma once
#include <memory>
#include <string>
#include <vector>

struct SDL_AudioStream;

namespace eng {

// Our own forward declaration this time. Other code can hold a pointer to
// a Sound, but only audio.cpp needs to know what is inside one.
struct Sound;  // defined in audio.cpp

// Opens the loudspeaker in the constructor, and closes it in the
// destructor. It is the same ownership pattern as Window.
//
// Plays short sounds. If the computer has no audio device, it stays silent.
class Audio {
public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    // A std::shared_ptr is an owner that can be shared. The sound is
    // deleted when the last owner lets go. We prefer unique_ptr, but
    // that one needs to know the full type in order to delete it, and
    // a shared_ptr works without.
    //
    // "const" means that nobody can change the sound once it is loaded.
    std::shared_ptr<const Sound> load(const std::string& wavPath);  // null on failure

    // Volume 1 is normal, and 0 is silent.
    void play(const Sound& sound, float volume = 1);

private:
    // SDL's number for the loudspeaker. Zero means that we have none.
    unsigned int device = 0;

    // A list, so that several sounds can be heard at the same time.
    std::vector<SDL_AudioStream*> voices;  // each voice plays one sound at a time
};

}  // namespace eng
