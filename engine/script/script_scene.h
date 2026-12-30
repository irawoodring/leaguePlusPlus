// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/script/script_scene.h
//
// A Scene that hands everything over to Lua.
//
// Compare this with PlayScene in samples/pong/pong.cc. That scene contains the
// rules of a game. This one contains none, and asks the scripts instead.

#ifndef LEAGUE_ENGINE_SCRIPT_SCRIPT_SCENE_H_
#define LEAGUE_ENGINE_SCRIPT_SCRIPT_SCENE_H_
#include <memory>
#include <string>
#include <vector>

#include "engine/core/scene.h"
#include "engine/script/scripts.h"
#include "engine/services/renderer.h"
#include "engine/services/services.h"
#include "engine/systems/physics.h"
#include "engine/world/entity.h"

namespace league {

// A scene whose whole game is written in Lua.
//
// ": public Scene" means "a ScriptScene is a kind of Scene".
class ScriptScene : public Scene {
 public:
  // Remembers the folder that holds the Lua files, and the name of the first
  // level. Nothing is loaded until start().
  ScriptScene(std::string folder, std::string first_level);

  // Starts Lua, and loads the first level.
  //
  // "override" says that we are replacing a virtual function of Scene. If we
  // misspell its name, the compiler tells us that there is nothing to
  // replace.
  void Start(Services& services) override;

  // These are called by the engine, at the moments that are described in
  // scene.h.
  void Update(Services& services, float dt) override;
  void OnContact(Services& services, const Contact& contact) override;
  void DrawOverlay(Renderer& renderer) override;
  std::vector<std::string> Describe(EntityId id) override;

  // Returns the scripts, for the tests. Only call this after start().
  Scripts& scripts() { return *scripts_; }

 private:
  // Remembered from the constructor until start() needs them.
  //
  // The scripts cannot be created until start(), when we are given the
  // Services. So this is a pointer, which is empty at first.
  std::string folder_;
  std::string first_level_;
  std::unique_ptr<Scripts> scripts_;
};

}  // namespace league

#endif  // LEAGUE_ENGINE_SCRIPT_SCRIPT_SCENE_H_
