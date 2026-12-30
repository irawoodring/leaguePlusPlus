// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/assets.h
//
// Loads pictures and sounds, and remembers them.
//
// ASSETS are the files a game needs besides its code. A level may contain 200
// coins, but they all use the same picture. Loading it 200 times would be slow
// and waste memory. So we load it the first time somebody asks, keep it, and
// hand out the same one every time after that. This is called CACHING.

#ifndef LEAGUE_ENGINE_SERVICES_ASSETS_H_
#define LEAGUE_ENGINE_SERVICES_ASSETS_H_
#include <map>
#include <memory>
#include <string>

#include "engine/services/audio.h"
#include "engine/services/renderer.h"
#include "engine/services/texture.h"

namespace league {

// Loads each file once and keeps it. Assets is the OWNER of every picture and
// sound, so the pointers it returns stay valid until the engine shuts down.
// Everyone else only borrows them. Example:
//
//     sprite.texture = services.assets.GetTexture("tiles.png");
class Assets {
 public:
  // Remembers where to look for files. Nothing is loaded yet.
  //
  // It needs the Renderer to load pictures, and Audio to load sounds, so they
  // are passed in. Both must outlive this object. Needing something and being
  // given it from outside is called DEPENDENCY INJECTION. It only means "do
  // not reach for a global variable".
  Assets(Renderer& renderer, Audio& audio, std::string folder);

  // There is one Assets, and everybody shares it. See window.h.
  Assets(const Assets&) = delete;
  Assets& operator=(const Assets&) = delete;

  // Returns a picture, and loads it if this is the first time. "file" is a
  // name inside the asset folder, such as "tiles.png". Never returns null: if
  // the file is missing, you get a pink chessboard.
  const Texture* GetTexture(const std::string& file);

  // Returns a sound, in the same way. Returns null if it cannot be loaded.
  const Sound* GetSound(const std::string& file);

 private:
  // REFERENCE MEMBERS. The Renderer and Audio belong to the Engine, which
  // outlives us, so it is safe to refer to them.
  Renderer& renderer_;
  Audio& audio_;
  std::string folder_;

  // From file names to the things we have already loaded. When Assets is
  // destroyed, so are the maps, and everything they own.
  std::map<std::string, std::unique_ptr<Texture>> textures_;
  std::map<std::string, std::shared_ptr<const Sound>> sounds_;
};

}  // namespace league

#endif  // LEAGUE_ENGINE_SERVICES_ASSETS_H_
