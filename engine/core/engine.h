// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/core/engine.h
//
// Puts all the parts together, and runs the game.
//
// If you want to know how a game works, read Engine::Run() and Engine::Step()
// in engine.cc. Everything else in this project exists to support them.

#ifndef LEAGUE_ENGINE_CORE_ENGINE_H_
#define LEAGUE_ENGINE_CORE_ENGINE_H_
#include <memory>
#include <string>

// This list is a summary of the whole engine: these are the parts that it is
// built from.
#include "engine/core/inspector.h"
#include "engine/core/scene.h"
#include "engine/platform/window.h"
#include "engine/services/assets.h"
#include "engine/services/audio.h"
#include "engine/services/input.h"
#include "engine/services/renderer.h"
#include "engine/services/services.h"

namespace league {

// Settings that a game chooses before it starts.
//
// Putting them in a struct is nicer than a function with seven parameters,
// whose order nobody remembers.
struct Config {
  std::string title = "Game";

  // The size of the picture, in pixels.
  int width = 1280;
  int height = 720;

  // Where to find the pictures and sounds.
  std::string asset_folder;

  // Used by tests, and by --frames and --screenshot on the command line.
  bool headless = false;
  int max_steps = 0;  // 0 means run until the player quits
  std::string screenshot;
};

// Owns every part of the engine, and runs the game. Most games use RunGame(),
// at the end of this file, and never make an Engine themselves.
//
// A STEP is 1/60 of a second of game time. Every step is the same length, on
// every computer. engine.cc explains why.
class Engine {
 public:
  // The length of one step, in seconds. "static" means that there is one
  // value for the whole class. "constexpr" means that it never changes.
  static constexpr float kStepTime = 1.0f / 60.0f;

  // Opens the window, and gets everything ready. Throws std::runtime_error if
  // that fails.
  explicit Engine(const Config& config);

  // There is only one window, so there is only one Engine. See window.h.
  Engine(const Engine&) = delete;
  Engine& operator=(const Engine&) = delete;

  // Begins with this scene. The engine becomes its owner.
  void Start(std::unique_ptr<Scene> first);

  // Runs the main loop until the game ends. It calls Step() and Draw(), again
  // and again.
  void Run();

  // Moves the game forward by one step, unless it is paused. Tests call this
  // directly.
  //
  // PAUSING
  // F2 stops the game, and starts it again. F3 moves a stopped game forward
  // by exactly one step. Use them together with F1 to see what really happens
  // when two things collide. During a pause, you can also click something,
  // and the Inspector shows what it is made of.
  //
  // This is for finding mistakes, so it works in every game, and the scene
  // does not have to do anything for it.
  void Step();

  // Draws one picture. "alpha" is explained at Blend(), in sprites.cc.
  void Draw(float alpha);

  // Return parts of the engine, so that the tests can look inside.
  Scene& current_scene() { return *scene_; }
  Input& input() { return input_; }
  const Inspector& inspector() const { return inspector_; }

 private:
  // Switches to another scene, and destroys the old one.
  void Enter(std::unique_ptr<Scene> next);

  // Handles the keys that work in every game. Returns false if the game is
  // paused, and should not move.
  bool HandleEngineKeys();

  // The engine OWNS all of these, simply by having them as members. When the
  // Engine is destroyed, they are too, and nobody has to write any clean-up.
  //
  // Order matters. These are created top to bottom and destroyed bottom to
  // top, so textures (in assets) are freed before the renderer that made
  // them.
  Config config_;

  // First come the parts that the others depend on.
  Window window_;
  Renderer renderer_;
  Input input_;
  Audio audio_;
  Assets assets_;

  // Refers to the three above it, ready to be handed to the scenes.
  Services services_;

  // A unique_ptr, because we do not know which kind of Scene it will be. It
  // could be a PlayScene or a ScriptScene, and those have different sizes.
  std::unique_ptr<Scene> scene_;

  // Whether F1 has been pressed, to show the physics shapes.
  bool show_bodies_ = false;

  // Whether F2 has stopped the game, and how many steps it has taken so far.
  bool paused_ = false;
  int steps_taken_ = 0;

  // Shows the entity that was clicked during a pause.
  Inspector inspector_;
};

// Creates the engine, runs the game, and reports any start-up failure. Call it
// from main(). Options: --frames N, --screenshot FILE, --headless
//
// The second parameter is a FUNCTION POINTER: you pass in a function that makes
// the first scene. We need it later, when the engine exists, and not now.
// "argc" and "argv" are the words typed on the command line.
int RunGame(Config config, std::unique_ptr<Scene> (*make_first_scene)(),
            int argc, char** argv);

}  // namespace league

#endif  // LEAGUE_ENGINE_CORE_ENGINE_H_
