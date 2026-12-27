// assets.hpp: loads pictures and sounds, and remembers them.
//
// ASSETS are the files a game needs besides its code. A level may
// contain 200 coins, but they all use the same picture. Loading it 200
// times would be slow and waste memory. So we load it the first time
// somebody asks, keep it, and hand out the same one every time after
// that. This is called CACHING.

#pragma once

// std::filesystem understands file paths on every operating system.
#include <filesystem>
#include <map>
#include <memory>
#include <string>

namespace eng {

// Forward declarations, because this header only refers to these types.
class Audio;
class Renderer;
class Texture;
struct Sound;

// Assets is the OWNER of every picture and sound. Everyone else only
// borrows them, by holding an ordinary pointer.
//
// Loads each file once and keeps it. Assets owns everything it returns, so the
// pointers stay valid until the engine shuts down.
class Assets {
public:
    // It needs the Renderer to load pictures, and Audio to load sounds,
    // so they are passed in. Needing something and being given it from
    // outside is called DEPENDENCY INJECTION. It only means "do not
    // reach for a global variable".
    Assets(Renderer& renderer, Audio& audio, std::filesystem::path folder);

    // The body is in the .cpp file. Deleting a Texture requires its full
    // details, and here we only know its name.
    ~Assets();

    // "file" is a name inside the asset folder, such as
    // "tiles.png". You always get a picture. If the file is
    // missing, it is a pink chessboard.
    const Texture* texture(const std::string& file);
    const Sound* sound(const std::string& file);  // null if it cannot be loaded

private:
    // REFERENCE MEMBERS. The Renderer and Audio belong to the Engine,
    // which outlives us, so it is safe to refer to them.
    Renderer& renderer;
    Audio& audio;
    std::filesystem::path folder;

    // From file names to the things we have already loaded. When Assets
    // is destroyed, so are the maps, and everything they own.
    std::map<std::string, std::unique_ptr<Texture>> textures;
    std::map<std::string, std::shared_ptr<const Sound>> sounds;
};

}  // namespace eng
