// services.hpp: the toolbox that is handed to every scene.

#pragma once

namespace eng {

// We only store references, so the names are enough.
class Input;

// A name is enough for a reference. See "forward
// declaration" in window.hpp.
class Audio;
class Assets;

// Why not simply make these GLOBAL, so that any code can use them
// anywhere? Because then any code might, and to find out what a
// function does, you would have to read all of it. If a function
// has no Services parameter, you know at a glance that it cannot
// play sounds or read the keyboard.
//
// What game code may use. Passing this around, instead of using globals, means
// a function's parameters tell you everything it depends on.
struct Services {
    // The keyboard, the loudspeaker, and the pictures and sounds. They
    // all belong to the Engine, and are only lent out here.
    Input& input;
    Audio& audio;
    Assets& assets;
};

}  // namespace eng
