// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/services.hpp
//
// The toolbox that is handed to every scene.

#ifndef LEAGUE_ENGINE_SERVICES_SERVICES_HPP_
#define LEAGUE_ENGINE_SERVICES_SERVICES_HPP_

namespace eng {

// We only store references, so the names are enough. See "forward declaration"
// in window.hpp.
class Input;

class Audio;
class Assets;

// What game code may use. The engine makes one, and passes it to every scene.
// Example:
//
//     if (services.input.pressed("jump")) { ... }
//
// Why not simply make these GLOBAL, so that any code can use them anywhere?
// Because then any code might, and to find out what a function does, you would
// have to read all of it. If a function has no Services parameter, you know at
// a glance that it cannot play sounds or read the keyboard.
struct Services {
    // The keyboard, the loudspeaker, and the pictures and sounds. They all
    // belong to the Engine, and are only lent out here.
    Input& input;
    Audio& audio;
    Assets& assets;
};

}  // namespace eng

#endif  // LEAGUE_ENGINE_SERVICES_SERVICES_HPP_
