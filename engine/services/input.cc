// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/input.cc
//
// Keeps track of the keyboard and the mouse.
//
// HOW A PROGRAM HEARS ABOUT KEYS
// The operating system does not let us look at the keyboard directly. It sends
// EVENTS instead: "this key went down", "that key came up". We read them in
// Poll(), and remember the result, so the game can ask at any moment.

// Our own header first. See log.cc for the reason.
#include "engine/services/input.h"

#include <SDL3/SDL.h>

// <algorithm> has ready-made loops, such as "find" and "is any of these true?".
#include <algorithm>
#include <string>
#include <vector>

// For LogError(), to report keys that do not exist.
#include "engine/platform/log.h"

// To find out where the mouse is in the picture.
#include "engine/services/renderer.h"

namespace league {

// Keys and mouse buttons share one list, so that Down() and Pressed() work for
// both. SDL numbers the keys from 0 to 511, and the buttons from 1. So we add
// 1000 to a button, and then the two can never be confused.
static constexpr int kFirstMouseButton = 1000;

// Returns our number for the name of a key or a button, or 0 if there is no
// such thing. SDL uses 0 for "unknown" as well.
static int CodeFromName(const std::string& name) {
  if (name == "Mouse Left") {
    return kFirstMouseButton + SDL_BUTTON_LEFT;
  }
  if (name == "Mouse Right") {
    return kFirstMouseButton + SDL_BUTTON_RIGHT;
  }
  if (name == "Mouse Middle") {
    return kFirstMouseButton + SDL_BUTTON_MIDDLE;
  }

  // A SCANCODE is the number of a key's place on the keyboard.
  return SDL_GetScancodeFromName(name.c_str());
}

// The usual controls. One key may do several things: Up means both "up" and
// "jump", and a game uses whichever one it needs.
Input::Input() {
  Bind("left", {"Left", "A"});
  Bind("right", {"Right", "D"});
  Bind("up", {"Up", "W"});
  Bind("down", {"Down", "S"});
  Bind("jump", {"Space", "Up", "W"});
  Bind("confirm", {"Return", "Space"});
  Bind("restart", {"R"});
  Bind("click", {"Mouse Left"});
  Bind("right_click", {"Mouse Right"});

  // These belong to the engine. See Engine::Step().
  Bind("debug", {"F1"});
  Bind("debug_pause", {"F2"});
  Bind("debug_step", {"F3"});
  Bind("debug_select", {"Mouse Left"});
  Bind("mute", {"F4"});
  Bind("quit", {"Escape"});
}

// Turns names such as "Space" into numbers, and stores them.
bool Input::Bind(const std::string& action,
                 const std::vector<std::string>& keys) {
  // A new, empty list, which the loop below fills.
  std::vector<int> codes;
  bool all_found = true;

  // A RANGE-BASED FOR LOOP: "for each key in keys". It is shorter and safer
  // than counting with an index, because it cannot run off the end.
  for (const std::string& key : keys) {
    const int code = CodeFromName(key);

    // Report a spelling mistake, rather than having a key that silently
    // does nothing.
    if (code == SDL_SCANCODE_UNKNOWN) {
      LogError("Unknown key name '" + key + "' for action '" + action + "'");
      all_found = false;
    } else {
      // push_back adds one item to the end of a vector.
      codes.push_back(code);
    }
  }

  // Square brackets on a map mean "the entry for this key". It is created if
  // it did not exist, and replaced if it did.
  bindings_[action] = codes;
  return all_found;
}

// Held by a test, or by a real key.
bool Input::Down(const std::string& action) const {
  // "return true" leaves the function at once. We do not need to look
  // further.
  if (simulated_down_.contains(action)) {
    return true;
  }

  // find() returns an ITERATOR, which marks a position in the container. If
  // there is no such entry, we get end(), which means "past the last one".
  const auto found = bindings_.find(action);

  // Nobody has set up an action with this name, so it cannot be held down.
  if (found == bindings_.end()) {
    return false;
  }

  // "Is any of the keys for this action held down?"
  //
  // The part that begins with [&] is a LAMBDA: a small function without a
  // name, written right where it is needed. The [&] lets it use the variables
  // around it. found->second is the map entry's value, and found->first its
  // key.
  return std::ranges::any_of(found->second,
                             [&](int key) { return keys_down_.contains(key); });
}

// contains() asks a set whether something is in it.
bool Input::Pressed(const std::string& action) const {
  return just_pressed_.contains(action);
}

// erase() also tells us how many things it has removed. Here that is 1 if the
// action was in the set, and 0 if it was not.
bool Input::Consume(const std::string& action) {
  return just_pressed_.erase(action) > 0;
}

// Compare the keys of this action with those of every other action. If they
// share one, forget the press.
void Input::ForgetKeysOf(const std::string& action) {
  const auto found = bindings_.find(action);
  if (found == bindings_.end()) {
    return;
  }
  const std::vector<int>& taken = found->second;

  for (const auto& [other, keys] : bindings_) {
    const bool shared = std::ranges::any_of(keys, [&](int key) {
      return std::ranges::find(taken, key) != taken.end();
    });
    if (shared) {
      just_pressed_.erase(other);
    }
  }
}

// Pressing both directions at once gives 1 - 1 = 0, so the player stands still
// instead of favouring one side.
float Input::Axis(const std::string& name) const {
  // "==" asks whether two things are equal, and gives true or false. A single
  // "=" stores a value. Mixing them up is a mistake that everybody makes
  // once.
  const bool horizontal = name == "horizontal";
  const float positive = Down(horizontal ? "right" : "up") ? 1.0f : 0.0f;
  const float negative = Down(horizontal ? "left" : "down") ? 1.0f : 0.0f;
  return positive - negative;
}

// Letting go is simple: forget the key, and leave early.
void Input::SetKey(int key, bool is_down) {
  // The key was released.
  if (!is_down) {
    keys_down_.erase(key);
    return;
  }

  // Every item in a map is a pair. [action, keys] unpacks it into two names.
  //
  // The "!Down(action)" matters. If Space is already held, then also pressing
  // Up is not a new jump. The game sees one action, and not two keys.
  for (const auto& [action, keys] : bindings_) {
    if (std::ranges::find(keys, key) != keys.end() && !Down(action)) {
      just_pressed_.insert(action);
    }
  }

  // We remember the key only after the loop. Otherwise Down(action) would
  // already be true, and no press would ever be noticed.
  keys_down_.insert(key);
}

// The same logic, for pretend presses made by the tests.
void Input::Simulate(const std::string& action, bool is_down) {
  // It is only a new press if the action was not already held.
  if (is_down && !Down(action)) {
    just_pressed_.insert(action);
  }
  if (is_down) {
    simulated_down_.insert(action);
  } else {
    simulated_down_.erase(action);
  }
}

// Events wait in a queue. We take them out one at a time, until SDL_PollEvent
// returns false because the queue is empty.
void Input::Poll(const Renderer& renderer) {
  // SDL fills in this variable for each event.
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    // "switch" chooses between many cases of one value. Each case needs a
    // "break", or C++ would carry on into the next one.
    switch (event.type) {
      // The player clicked the button that closes the window.
      case SDL_EVENT_QUIT:
        quit_ = true;
        break;

      // When you hold a key, the keyboard sends repeats, as when you type
      // "aaaaaa". Those are not new presses, so we ignore them.
      case SDL_EVENT_KEY_DOWN:
        if (!event.key.repeat) {
          SetKey(event.key.scancode, true);
        }
        break;
      case SDL_EVENT_KEY_UP:
        SetKey(event.key.scancode, false);
        break;

      // The mouse speaks in places in the window. We want to know the
      // place in the picture, and the Renderer can tell us.
      case SDL_EVENT_MOUSE_MOTION:
        mouse_position_ =
            renderer.WindowToScreen({event.motion.x, event.motion.y});
        break;

      // Treat a button just like a key. We look at the position again,
      // because the first click after coming back from another program
      // may arrive before any movement does.
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
      case SDL_EVENT_MOUSE_BUTTON_UP:
        mouse_position_ =
            renderer.WindowToScreen({event.button.x, event.button.y});
        SetKey(kFirstMouseButton + event.button.button, event.button.down);
        break;

      // Key-up events go to another program after we lose focus, so
      // without this the player would keep running.
      case SDL_EVENT_WINDOW_FOCUS_LOST:
        keys_down_.clear();
        break;

      // Ignore all other kinds of event, such as turning the mouse wheel.
      default:
        break;
    }
  }
}

// A press lasts for exactly one step of the game. See Engine::Step().
void Input::EndStep() { just_pressed_.clear(); }

}  // namespace league
