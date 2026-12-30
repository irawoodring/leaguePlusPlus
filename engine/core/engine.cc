// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/core/engine.cc
//
// The main loop. This is the heart of the engine.

#include "engine/core/engine.h"

#include <algorithm>

// std::exception is the parent of all the errors we might catch.
#include <exception>
#include <memory>
#include <string>
#include <utility>

// Compare these with the header. Only what the header itself needs is included
// there. Whatever just this file needs is included here.
#include "engine/core/scene.h"
#include "engine/math/vec2.h"
#include "engine/platform/clock.h"
#include "engine/platform/log.h"
#include "engine/systems/physics.h"
#include "engine/systems/sprites.h"
#include "engine/world/entity.h"

namespace league {

// Members are created in the order they are listed in the class: the window
// first, because the renderer needs it, and then the renderer, because the
// assets need that. The body is empty, as there is nothing left to do.
Engine::Engine(const Config& c)
    : config_(c),
      window_(c.title, c.width, c.height, c.headless),
      renderer_(window_),
      assets_(renderer_, audio_, c.asset_folder),
      services_{input_, audio_, assets_} {}

// Makes "next" the current scene.
void Engine::Enter(std::unique_ptr<Scene> next) {
  // Three things happen in this short line:
  // - The scene that we had until now is destroyed, with everything in it.
  // - "scene_" becomes the owner of the new one.
  // - "next" is left empty. It is nullptr from now on.
  //
  // Without std::move, this would be an attempt to COPY the unique_ptr, and
  // the compiler would not allow it. There can only be one owner.
  //
  // From here on we must write "scene_", and never "next". Following an empty
  // pointer would crash the game.
  scene_ = std::move(next);

  // The new scene numbers its entities from 1 again.
  inspector_.Clear();

  // Tell the camera how large the picture is, so that it can convert between
  // pixels and metres.
  scene_->world().camera().screen_size = renderer_.screen_size();

  // Let the new scene set itself up.
  scene_->Start(services_);

  // Whatever Start() spawned should be there for the very first step.
  scene_->world().Flush();

  // Do not slide the camera in from wherever it was before.
  scene_->world().camera().previous_center = scene_->world().camera().center;
}

// A public name for the same thing.
//
// The scene is handed on twice: the caller gives it to "first", and we give it
// to Enter(). A parameter with a name is never moved by itself, even if it is
// about to disappear. So we have to write std::move.
void Engine::Start(std::unique_ptr<Scene> first) { Enter(std::move(first)); }

// Consume() is like Pressed(), but the press is gone afterwards. We need that
// here. While the game is paused, presses are not forgotten at the end of the
// step, and so F2 would be seen again and again.
bool Engine::HandleEngineKeys() {
  if (input_.Pressed("quit")) {
    input_.RequestQuit();
  }

  // "!show_bodies_" is the opposite of what it was, so F1 turns the view on and
  // off.
  if (input_.Consume("debug")) {
    show_bodies_ = !show_bodies_;
  }

  // F4 switches the sound off and on, which your neighbours will like.
  if (input_.Consume("mute")) {
    audio_.set_muted(!audio_.muted());
  }

  // F2 stops the game, or lets it go on.
  if (input_.Consume("debug_pause")) {
    paused_ = !paused_;

    // Whatever was pressed during the pause is old news by now. Without
    // this, the player might jump as soon as the game goes on.
    if (!paused_) {
      input_.EndStep();
    }
  }

  // During a pause, a click chooses something to inspect. It is not meant for
  // the game, so forget whatever else that mouse button does, such as
  // shooting.
  if (paused_ && input_.Pressed("debug_select")) {
    input_.ForgetKeysOf("debug_select");
    inspector_.Select(scene_->world(),
                      scene_->world().camera().ToWorld(input_.mouse()));
  }

  // F3 takes one step. If the game was still running, it stops it first.
  if (input_.Consume("debug_step")) {
    paused_ = true;
    return true;
  }
  return !paused_;
}

// The order matters:
// 1. Remember where everything is now.
// 2. Let the game decide what to do.
// 3. Move everything.
// 4. Tell the game what bumped into what.
// 5. Add and remove entities, now that nobody is looping over them.
void Engine::Step() {
  World& world = scene_->world();

  // 1. Remember. This is needed to draw smoothly in between steps.
  world.camera().previous_center = world.camera().center;

  // "Entity&" with the & is important. Without it, "e" would be a copy, and
  // we would be changing the copy instead of the real entity.
  for (Entity& e : world.entities()) {
    e.previous = e.transform;
  }

  // Leave now if the game is paused. Everything has been remembered just as
  // it is, so the picture stands perfectly still.
  //
  // We skip input.EndStep() as well, on purpose. If you press Space during
  // the pause, and then F3, that step sees the press. So you can watch a jump
  // from its very beginning.
  if (!HandleEngineKeys()) {
    return;
  }
  ++steps_taken_;

  // 2. The game's own rules, such as "jump if Space was pressed".
  scene_->Update(services_, kStepTime);

  // 3. Physics.
  scene_->physics().Step(world, kStepTime);

  // 4. Contacts.
  for (const Contact& contact : scene_->physics().contacts()) {
    scene_->OnContact(services_, contact);
  }

  // 5. Tidy up.
  AnimateSprites(world, kStepTime);
  world.Flush();
  input_.EndStep();

  // Only change scene here, at the very end. If a scene were deleted in the
  // middle of its own Update(), it would crash.
  //
  // With std::move, we let Enter() take the new scene out of the old one.
  // This has to happen before the old scene is destroyed. Otherwise the new
  // one, which it owns, would be destroyed too.
  if (scene_->next_) {
    Enter(std::move(scene_->next_));
  }
}

// Copy the camera, so that we can adjust it for this one picture.
void Engine::Draw(float alpha) {
  Camera camera = scene_->world().camera();
  camera.center = Lerp(camera.previous_center, camera.center, alpha);

  // From now on, everything is drawn as this camera sees it.
  renderer_.set_camera(camera);

  // Later things are painted over earlier ones, so draw from back to front.
  renderer_.Begin(scene_->background());
  DrawSprites(scene_->world(), renderer_, alpha);
  if (show_bodies_) {
    DrawBodies(scene_->world(), renderer_, alpha);
  }
  scene_->DrawOverlay(renderer_);

  // Remind people that the sound is off, in the bottom right corner. It is
  // easy to forget, and then to look for a mistake that is not there.
  if (audio_.muted()) {
    const std::string text = "MUTED  F4: sound on";
    const Vec2 corner =
        renderer_.screen_size() - Vec2{Renderer::TextWidth(text, 2) + 16, 32};
    renderer_.FillScreenRect(
        {corner.x, corner.y, renderer_.screen_size().x - corner.x, 32},
        {0, 0, 0, 200});
    renderer_.DrawText(corner + Vec2{8, 8}, text, 2, {255, 220, 90, 255});
  }

  // Say that the game is paused, in the top right corner. Otherwise somebody
  // who pressed F2 by accident would think that it had crashed.
  if (paused_) {
    inspector_.Draw(*scene_, renderer_);
    const std::string text = "PAUSED at step " + std::to_string(steps_taken_) +
                             "  F2: go on  F3: one step";
    const float width = Renderer::TextWidth(text, 2) + 16;
    renderer_.FillScreenRect({renderer_.screen_size().x - width, 0, width, 32},
                             {0, 0, 0, 200});
    renderer_.DrawText({renderer_.screen_size().x - width + 8, 8}, text, 2,
                       {255, 220, 90, 255});
  }
}

// THE MAIN LOOP
//
// Every game has a loop like this: read the input, update the game, draw it,
// and repeat until the player quits. The question is how much time should pass
// in each update.
//
// First idea: measure how long the last picture took, and move by that much. It
// sounds right, but it makes the physics different on every computer. On a slow
// one, the steps are so large that a ball can jump right through a wall.
//
// Better idea: always move by the same small step, and take as many steps as
// are needed to keep up with the clock. This is called a FIXED TIMESTEP.
//
// Think of the accumulator as a jar of time. Every picture pours some in, and
// every step takes 1/60 of a second out.
//
// - Slow computer, 30 pictures a second: 2 steps for each picture.
// - Fast screen, 120 pictures a second: a step for every other picture. In
//   between, Draw() blends the positions, so it still looks smooth.
void Engine::Run() {
  // The game always advances in steps of exactly 1/60 s, however fast the
  // computer is. The accumulator holds real time not yet turned into steps.
  float accumulator = 0;

  // How many steps we have taken so far.
  int steps = 0;
  Clock clock;

  // How much real time has passed since the last time round?
  while (!input_.quit_requested()) {
    const float elapsed = clock.Restart();

    // If the computer goes to sleep for an hour, there would be 216,000
    // steps to catch up on! With the cap, the game just pauses instead.
    //
    // With a step limit, ignore real time: every run is then identical.
    // Otherwise cap long pauses, or the game would try to catch up forever.
    accumulator += config_.max_steps > 0 ? kStepTime : std::min(elapsed, 0.25f);

    // Find out what the player has done.
    input_.Poll(renderer_);

    // Music needs regular attention, even while the game is paused.
    audio_.Update();

    // Take steps until there is less than one step's worth of time in the
    // jar.
    while (accumulator >= kStepTime && !input_.quit_requested()) {
      Step();
      accumulator -= kStepTime;

      // Count the step, and stop if that was the last one we were asked
      // for.
      if (++steps == config_.max_steps) {
        input_.RequestQuit();
      }
    }

    // What is left in the jar tells us how far we are towards the next
    // step, from 0 to 1.
    Draw(accumulator / kStepTime);
    // Read the picture before Present(), which may discard it.
    if (input_.quit_requested() && !config_.screenshot.empty()) {
      renderer_.SaveScreenshot(config_.screenshot);
    }
    renderer_.Present();
  }
}

int RunGame(Config config, std::unique_ptr<Scene> (*make_first_scene)(),
            int argc, char** argv) {
  // If anything inside "try" throws an error, we jump to "catch" below. On
  // the way there, every object that was made is destroyed properly.
  try {
    // argv[0] is the name of the program itself, so start from 1.
    // "argv[++i]" moves on to the next word, which is the value for this
    // option.
    for (int i = 1; i < argc; ++i) {
      // A chain of if and else: only the first one that fits is used.
      const std::string option = argv[i];
      if (option == "--headless") {
        config.headless = true;
      } else if (option == "--frames" && i + 1 < argc) {
        config.max_steps = std::stoi(argv[++i]);
      } else if (option == "--screenshot" && i + 1 < argc) {
        config.screenshot = argv[++i];
      } else {
        LogError("Ignoring unknown option " + option);
      }
    }

    // Here the whole engine comes to life. When this block ends, it is
    // destroyed, and the window closes.
    Engine engine(config);

    // Make the first scene, and play until the player quits.
    engine.Start(make_first_scene());
    engine.Run();

    // The number that a program returns tells the computer how it went. By
    // custom, 0 means success, and anything else means failure.
    return 0;
  } catch (const std::exception& e) {
    LogError(e.what());
    return 1;
  }
}

}  // namespace league
