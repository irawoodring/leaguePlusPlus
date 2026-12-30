// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: assignments/tests/temporary_game.h
//
// A Lua game in a temporary folder, for the tests of the assignments.
//
// The tests need levels and scripts of their own. They must not put them into
// your game, so they work with a copy, which is deleted afterwards.

#ifndef LEAGUE_ASSIGNMENTS_TESTS_TEMPORARY_GAME_H_
#define LEAGUE_ASSIGNMENTS_TESTS_TEMPORARY_GAME_H_
#include <memory>
#include <string>

#include "engine/core/engine.h"
#include "engine/script/script_scene.h"
#include "engine/services/input.h"
#include "tests/temporary_folder.h"

// Makes a folder for a game, and runs the game that you put into it. Example:
//
//     TemporaryGame game;
//     game.Write("prefabs.lua", "return {}");
//     game.Start("one");
class TemporaryGame {
 public:
  // Makes an empty game.
  TemporaryGame() = default;

  // Makes a copy of a whole game.
  explicit TemporaryGame(const std::string& original) {
    folder_.CopyFrom(original);
  }

  // There must only be one owner of the folder. See window.h.
  TemporaryGame(const TemporaryGame&) = delete;
  TemporaryGame& operator=(const TemporaryGame&) = delete;

  // Writes one file of the game.
  void Write(const std::string& file, const std::string& text) const {
    folder_.Write(file, text);
  }

  // Starts the engine, without a window, at this level.
  void Start(const std::string& level) {
    league::Config config;
    config.headless = true;
    config.asset_folder = folder_.path() + "/assets";
    engine_ = std::make_unique<league::Engine>(config);
    engine_->Start(
        std::make_unique<league::ScriptScene>(folder_.path(), level));
  }

  // Moves the game forward.
  void Step(int count = 1) const {
    for (int i = 0; i < count; ++i) {
      engine_->Step();
    }
  }

  // Return the parts that a test wants to look at.
  league::ScriptScene& scene() const {
    return static_cast<league::ScriptScene&>(engine_->current_scene());
  }
  league::Input& input() const { return engine_->input(); }
  const std::string& error() const { return scene().scripts().error(); }

  // Returns one line of the text on the screen, or empty text if it is not
  // there.
  std::string hud(const std::string& slot) const {
    const auto& lines = scene().scripts().hud();
    const auto found = lines.find(slot);
    return found == lines.end() ? "" : found->second;
  }

 private:
  // Members are destroyed in reverse order. So the engine closes first, and
  // then the files that it was using are deleted.
  league::TemporaryFolder folder_;
  std::unique_ptr<league::Engine> engine_;
};

#endif  // LEAGUE_ASSIGNMENTS_TESTS_TEMPORARY_GAME_H_
