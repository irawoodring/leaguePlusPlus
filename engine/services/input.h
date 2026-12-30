// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/input.h
//
// What is the player pressing?
//
// There are two different questions a game can ask:
// - Down("right"):    is it being HELD? Good for walking.
// - Pressed("jump"):  did it go down JUST NOW? Good for jumping, because
//                     holding the button should not jump again and again.
//
// The buttons of the mouse work in the same way, as the actions "click" and
// "right_click". And mouse() tells you where it is.

#ifndef LEAGUE_ENGINE_SERVICES_INPUT_H_
#define LEAGUE_ENGINE_SERVICES_INPUT_H_

// Three CONTAINERS from the C++ library, which hold many values at once:
// - std::vector is a list, in order. This is the one you will use most.
// - std::map finds a value by its key, like looking up a word in a dictionary.
// - std::set only remembers which things are in it, and never twice.
#include <map>
#include <set>
#include <string>
#include <vector>

#include "engine/math/vec2.h"
#include "engine/services/renderer.h"

namespace league {

// Tells a game what the player is doing. Games ask about actions ("jump"), not
// keys, so the controls are easy to change in one place. Example:
//
//     if (input.Pressed("jump")) velocity.y = 14;
//
// It also lets the tests "press" an action with no keyboard at all.
class Input {
 public:
  // Sets up the default controls. This is a constructor with no parameters.
  Input();

  // There is only one player, so there is only one Input. See window.h.
  Input(const Input&) = delete;
  Input& operator=(const Input&) = delete;

  // Chooses which keys set off an action. Key names are SDL's, such as
  // "Space", "Left", "A" or "Return". The mouse buttons are "Mouse Left",
  // "Mouse Right" and "Mouse Middle". This lets either one fire:
  //
  //     input.Bind("shoot", {"X", "Mouse Left"});
  //
  // Returns false if one of the names does not exist. The others still work.
  bool Bind(const std::string& action, const std::vector<std::string>& keys);

  // Returns true while the action is being held.
  bool Down(const std::string& action) const;

  // Returns true only in the step when the action went down.
  bool Pressed(const std::string& action) const;

  // Returns -1, 0 or 1. "horizontal" is right minus left, and "vertical" is
  // up minus down.
  float Axis(const std::string& name) const;

  // Returns where the mouse is, in pixels from the top left corner of the
  // picture. That is right for buttons and menus. For a place in the world,
  // ask the camera to convert it:
  //
  //     const Vec2 target = world.camera().ToWorld(services.input.mouse());
  Vec2 mouse() const { return mouse_position_; }

  // Returns true once the player has closed the window or pressed Escape. The
  // main loop checks this to know when to stop.
  bool quit_requested() const { return quit_; }

  // Asks the main loop to stop, as if the player had closed the window.
  void RequestQuit() { quit_ = true; }

  // Returns the same as Pressed(), and then forgets the press, so that nobody
  // else sees it. The engine uses it for its own keys, such as F1.
  bool Consume(const std::string& action);

  // Forgets every press that may have come from the same keys as this action.
  // One mouse button can mean "click" to the game, "shoot" to a script, and
  // "inspect" to the engine. This lets the engine keep it for itself.
  void ForgetKeysOf(const std::string& action);

  // Reads new events from the operating system. The engine calls this once
  // per frame. Games do not need to. The Renderer is needed for the mouse,
  // since it knows how the picture fits into the window.
  void Poll(const Renderer& renderer);

  // Forgets the latest presses, so that each one is seen by one step only.
  // The engine calls this at the end of every step.
  void EndStep();

  // Presses or releases an action without a keyboard. Tests use this.
  // Simulate("jump", true) presses it, and Simulate("jump", false) lets go.
  void Simulate(const std::string& action, bool is_down);

  // Moves the mouse without a mouse, to a place in the picture.
  void SimulateMouse(Vec2 pixel) { mouse_position_ = pixel; }

 private:
  // Handles one key, or one mouse button, going down or coming up. Poll()
  // calls it.
  void SetKey(int key, bool is_down);

  // Read this type from the outside in: a map, from a name to a list of
  // numbers. SDL gives every key on the keyboard a number. For the buttons of
  // the mouse, we make up our own. See input.cc.
  std::map<std::string, std::vector<int>> bindings_;

  // Which keys, and which pretend actions, are being held at the moment.
  std::set<int> keys_down_;
  std::set<std::string> simulated_down_;

  // Actions that went down since the last step. EndStep() empties this.
  std::set<std::string> just_pressed_;
  Vec2 mouse_position_;
  bool quit_ = false;
};

}  // namespace league

#endif  // LEAGUE_ENGINE_SERVICES_INPUT_H_
