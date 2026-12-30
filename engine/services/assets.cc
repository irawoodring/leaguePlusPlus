// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/assets.cc
//
// Looks in the cache first, and loads only if it has to.

// Our own header first, as always. See log.cc for the reason.
#include "services/assets.h"

#include <utility>

namespace league {

// Copying text takes a little time. "f" is our own
// variable, and we do not need it after this line. So std::move lets "folder"
// take the text out of it, instead of making a second copy.
//
// This is only a small saving. "folder(f)" would work just as well here, unlike
// in World::spawn(), where std::move is required. But you will see it in a lot
// of C++ code, so it is good to recognise it.
//
// Notice that we do NOT move "r" and "a". They are references to things that
// belong to the Engine, and we are only borrowing them.
Assets::Assets(Renderer& r, Audio& a, std::string f)
    : renderer(r), audio(a), folder(std::move(f)) {}

// Have we loaded this file before?
const Texture* Assets::GetTexture(const std::string& file) {
    auto found = textures.find(file);

    // No, so load it and add it to the map. emplace() returns two things: where
    // the new entry is, and whether it was added. ".first" picks out the
    // position.
    //
    // The / goes between the parts of a path. It works on Windows as well.
    if (found == textures.end())
        found = textures.emplace(file, renderer.loadTexture(folder + "/" + file)).first;

    // found->second is the unique_ptr. get() returns a plain pointer for
    // borrowing, and the map still owns the picture.
    return found->second.get();
}

// Exactly the same, for sounds. If a sound cannot be loaded, we remember that
// as well (as null), so the error is reported only once.
const Sound* Assets::GetSound(const std::string& file) {
    auto found = sounds.find(file);
    if (found == sounds.end())
        found = sounds.emplace(file, audio.load(folder + "/" + file)).first;
    return found->second.get();
}

}  // namespace league
