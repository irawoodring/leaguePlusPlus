// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/platformer/main.cc
//
// Where the platformer program starts.
//
// The platformer: the week 11 milestone. The whole game is in the Lua files
// beside this one. Change a script while the game runs, and save it, to see the
// change at once.

#include <memory>
#include <string>

#include "engine/core/engine.h"
#include "engine/core/scene.h"
#include "engine/script/script_scene.h"

// The names that we use from the engine. See pong.cc for an explanation.
using league::Config;
using league::RunGame;
using league::Scene;
using league::ScriptScene;

int main(int argc, char** argv) {
  Config config;
  config.title = "Platformer";

  // GAME_FOLDER is the path of this folder. CMakeLists.txt fills it in, so
  // that the game reads its files from here, wherever the program itself is.
  config.asset_folder = std::string(GAME_FOLDER) + "/assets";

  // A lambda that makes the first scene. "-> std::unique_ptr<Scene>" says
  // what it returns: some kind of Scene. Without it, C++ would choose
  // ScriptScene.
  return RunGame(
      config,
      []() -> std::unique_ptr<Scene> {
        auto scene = std::make_unique<ScriptScene>(GAME_FOLDER, "level1");

        // A light blue sky.
        scene->set_background({126, 190, 230, 255});
        return scene;
      },
      argc, argv);
}
