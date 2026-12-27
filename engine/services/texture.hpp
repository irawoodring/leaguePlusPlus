// texture.hpp: one picture, stored on the graphics card.
//
// A TEXTURE is an image that has been copied into the memory of the
// graphics card (the GPU), where it can be drawn very quickly. Like
// a window, it must be given back when we have finished. So this
// class follows the same pattern as Window: the constructor takes
// it, and the destructor frees it.

#pragma once

// Only the name is needed here. See window.hpp for why.
struct SDL_Texture;

namespace eng {

// Other parts of the engine hold a "const Texture*". Such a pointer means
// "I am using this, but I do not own it". Only the owner may delete it.
//
// Owns one image on the GPU. Create textures through Assets or Renderer.
class Texture {
public:
    // "explicit" stops C++ from turning an SDL_Texture* into a
    // Texture behind our back. Taking ownership of something should
    // always be written out on purpose.
    explicit Texture(SDL_Texture* texture);  // takes ownership
    ~Texture();
    Texture(const Texture&) = delete;  // one owner, so it is freed exactly once
    Texture& operator=(const Texture&) = delete;

    // For the Renderer, which has to pass the real SDL texture to SDL.
    SDL_Texture* handle() const { return texture; }

private:
    SDL_Texture* texture;
};

}  // namespace eng
