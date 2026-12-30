// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/texture.hpp
//
// One picture, stored on the graphics card.
//
// A TEXTURE is an image that has been copied into the memory of the graphics
// card (the GPU), where it can be drawn very quickly. Like a window, it must be
// given back when we have finished. So this class follows the same pattern as
// Window: the constructor takes it, and the destructor frees it.

#ifndef LEAGUE_ENGINE_SERVICES_TEXTURE_HPP_
#define LEAGUE_ENGINE_SERVICES_TEXTURE_HPP_

// Only the name is needed here. See window.hpp for why.
struct SDL_Texture;

namespace eng {

// Owns one image on the GPU. Create textures through Assets or Renderer.
//
// Other parts of the engine hold a "const Texture*". Such a pointer means "I am
// using this, but I do not own it". Only the owner may delete it.
class Texture {
public:
    // Takes ownership of an SDL texture, which must not be freed by anyone
    // else.
    //
    // "explicit" stops C++ from turning an SDL_Texture* into a Texture behind
    // our back. Taking ownership of something should always be written out on
    // purpose.
    explicit Texture(SDL_Texture* texture);

    // Frees the picture on the graphics card.
    ~Texture();

    // There is only one owner, so the picture is freed exactly once.
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    // Returns the real SDL texture, for the Renderer to pass to SDL. This
    // object still owns it.
    SDL_Texture* handle() const { return texture; }

private:
    SDL_Texture* texture;
};

}  // namespace eng

#endif  // LEAGUE_ENGINE_SERVICES_TEXTURE_HPP_
