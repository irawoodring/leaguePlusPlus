// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/platform/window.cc
//
// Opens and closes the real window, using SDL.

#include "engine/platform/window.h"

// SDL is included here, and not in our headers. Only a few .cc files know that
// SDL exists, so we could change to another library without touching a single
// game.
#include <SDL3/SDL.h>

#include <stdexcept>
#include <string>

namespace league {

// "Window::" means that this function belongs to the class Window.
//
// The part after the colon is the MEMBER INITIALIZER LIST. It gives the members
// their first values, before the body between { and } runs.
Window::Window(const std::string& title, int width, int height, bool headless)
    : width_(width), height_(height), headless_(headless) {
  // A headless program runs without a screen. "Dummy" drivers make SDL
  // pretend that there is one, so the tests can run anywhere, even on a
  // server. These hints must be given before SDL starts.
  if (headless) {
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
  }

  // "!" means "not". SDL_Init returns true if it worked, so this reads "if
  // SDL did not start". Always check calls that can fail.
  //
  // "throw" reports a problem that this function cannot solve. It stops the
  // function at once, and goes back through its callers until one of them
  // catches it. Ours is caught in RunGame(), in core/engine.cc.
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    throw std::runtime_error(std::string("Could not start SDL: ") +
                             SDL_GetError());
  }

  // SDL wants the title as old-style C text, and c_str() provides that.
  //
  // The "|" joins two options together. High pixel density uses the full
  // detail of sharp modern screens.
  window_ =
      SDL_CreateWindow(title.c_str(), width, height,
                       SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);

  // A null pointer counts as false, so this means "if we did not get a
  // window".
  if (!window_) {
    // Copy the message first, because SDL_Quit() may wipe it.
    const std::string reason = SDL_GetError();
    SDL_Quit();  // A destructor does not run when its constructor throws.
    throw std::runtime_error("Could not open a window: " + reason);
  }
}

// Clean up in the opposite order to the setup: first the window, and then the
// library that made it.
Window::~Window() {
  SDL_DestroyWindow(window_);
  SDL_Quit();
}

}  // namespace league
