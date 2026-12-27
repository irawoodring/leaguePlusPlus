// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/input.cpp
//
// Keeps track of the keyboard and the mouse.
//
// HOW A PROGRAM HEARS ABOUT KEYS
// The operating system does not let us look at the keyboard directly. It sends
// EVENTS instead: "this key went down", "that key came up". We read them in
// poll(), and remember the result, so the game can ask at any moment.

// Our own header first. See log.cpp for the reason.
#include "services/input.hpp"

#include <SDL3/SDL.h>

// <algorithm> has ready-made loops, such as "find" and "is any of these true?".
#include <algorithm>

// For logError(), to report keys that do not exist.
#include "platform/log.hpp"

// To find out where the mouse is in the picture.
#include "services/renderer.hpp"

namespace eng {

// Keys and mouse buttons share one list, so that down() and pressed() work for
// both. SDL numbers the keys from 0 to 511, and the buttons from 1. So we add
// 1000 to a button, and then the two can never be confused.
static constexpr int firstMouseButton = 1000;

// Returns our number for the name of a key or a button, or 0 if there is no
// such thing. SDL uses 0 for "unknown" as well.
static int codeFromName(const std::string& name) {
    if (name == "Mouse Left") return firstMouseButton + SDL_BUTTON_LEFT;
    if (name == "Mouse Right") return firstMouseButton + SDL_BUTTON_RIGHT;
    if (name == "Mouse Middle") return firstMouseButton + SDL_BUTTON_MIDDLE;

    // A SCANCODE is the number of a key's place on the keyboard.
    return SDL_GetScancodeFromName(name.c_str());
}

// The usual controls. One key may do several things: Up means both "up" and
// "jump", and a game uses whichever one it needs.
Input::Input() {
    bind("left", {"Left", "A"});
    bind("right", {"Right", "D"});
    bind("up", {"Up", "W"});
    bind("down", {"Down", "S"});
    bind("jump", {"Space", "Up", "W"});
    bind("confirm", {"Return", "Space"});
    bind("restart", {"R"});
    bind("click", {"Mouse Left"});
    bind("right_click", {"Mouse Right"});

    // These belong to the engine. See Engine::step().
    bind("debug", {"F1"});
    bind("debug_pause", {"F2"});
    bind("debug_step", {"F3"});
    bind("debug_select", {"Mouse Left"});
    bind("mute", {"F4"});
    bind("quit", {"Escape"});
}

// Turns names such as "Space" into numbers, and stores them.
bool Input::bind(const std::string& action, const std::vector<std::string>& keys) {
    // A new, empty list, which the loop below fills.
    std::vector<int> codes;
    bool allFound = true;

    // A RANGE-BASED FOR LOOP: "for each key in keys". It is shorter and safer
    // than counting with an index, because it cannot run off the end.
    for (const std::string& key : keys) {
        const int code = codeFromName(key);

        // Report a spelling mistake, rather than having a key that silently
        // does nothing.
        if (code == SDL_SCANCODE_UNKNOWN) {
            logError("Unknown key name '" + key + "' for action '" + action + "'");
            allFound = false;
        } else {
            // push_back adds one item to the end of a vector.
            codes.push_back(code);
        }
    }

    // Square brackets on a map mean "the entry for this key". It is created if
    // it did not exist, and replaced if it did.
    bindings[action] = codes;
    return allFound;
}

// Held by a test, or by a real key.
bool Input::down(const std::string& action) const {
    // "return true" leaves the function at once. We do not need to look
    // further.
    if (simulatedDown.contains(action)) return true;

    // find() returns an ITERATOR, which marks a position in the container. If
    // there is no such entry, we get end(), which means "past the last one".
    const auto found = bindings.find(action);

    // Nobody has set up an action with this name, so it cannot be held down.
    if (found == bindings.end()) return false;

    // "Is any of the keys for this action held down?"
    //
    // The part that begins with [&] is a LAMBDA: a small function without a
    // name, written right where it is needed. The [&] lets it use the variables
    // around it. found->second is the map entry's value, and found->first its
    // key.
    return std::ranges::any_of(found->second, [&](int key) { return keysDown.contains(key); });
}

// contains() asks a set whether something is in it.
bool Input::pressed(const std::string& action) const { return justPressed.contains(action); }

// erase() also tells us how many things it has removed. Here that is 1 if the
// action was in the set, and 0 if it was not.
bool Input::consume(const std::string& action) { return justPressed.erase(action) > 0; }

// Compare the keys of this action with those of every other action. If they
// share one, forget the press.
void Input::forgetKeysOf(const std::string& action) {
    const auto found = bindings.find(action);
    if (found == bindings.end()) return;
    const std::vector<int>& taken = found->second;

    for (const auto& [other, keys] : bindings) {
        const bool shared = std::ranges::any_of(
            keys, [&](int key) { return std::ranges::find(taken, key) != taken.end(); });
        if (shared) justPressed.erase(other);
    }
}

// Pressing both directions at once gives 1 - 1 = 0, so the player stands still
// instead of favouring one side.
float Input::axis(const std::string& name) const {
    // "==" asks whether two things are equal, and gives true or false. A single
    // "=" stores a value. Mixing them up is a mistake that everybody makes
    // once.
    const bool horizontal = name == "horizontal";
    const float positive = down(horizontal ? "right" : "up") ? 1.0f : 0.0f;
    const float negative = down(horizontal ? "left" : "down") ? 1.0f : 0.0f;
    return positive - negative;
}

// Letting go is simple: forget the key, and leave early.
void Input::setKey(int key, bool isDown) {
    // The key was released.
    if (!isDown) {
        keysDown.erase(key);
        return;
    }

    // Every item in a map is a pair. [action, keys] unpacks it into two names.
    //
    // The "!down(action)" matters. If Space is already held, then also pressing
    // Up is not a new jump. The game sees one action, and not two keys.
    for (const auto& [action, keys] : bindings)
        if (std::ranges::find(keys, key) != keys.end() && !down(action)) justPressed.insert(action);

    // We remember the key only after the loop. Otherwise down(action) would
    // already be true, and no press would ever be noticed.
    keysDown.insert(key);
}

// The same logic, for pretend presses made by the tests.
void Input::simulate(const std::string& action, bool isDown) {
    // It is only a new press if the action was not already held.
    if (isDown && !down(action)) justPressed.insert(action);
    if (isDown) simulatedDown.insert(action);
    else simulatedDown.erase(action);
}

// Events wait in a queue. We take them out one at a time, until SDL_PollEvent
// returns false because the queue is empty.
void Input::poll(const Renderer& renderer) {
    // SDL fills in this variable for each event.
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        // "switch" chooses between many cases of one value. Each case needs a
        // "break", or C++ would carry on into the next one.
        switch (event.type) {
            // The player clicked the button that closes the window.
            case SDL_EVENT_QUIT: quit = true; break;

            // When you hold a key, the keyboard sends repeats, as when you type
            // "aaaaaa". Those are not new presses, so we ignore them.
            case SDL_EVENT_KEY_DOWN:
                if (!event.key.repeat) setKey(event.key.scancode, true);
                break;
            case SDL_EVENT_KEY_UP: setKey(event.key.scancode, false); break;

            // The mouse speaks in places in the window. We want to know the
            // place in the picture, and the Renderer can tell us.
            case SDL_EVENT_MOUSE_MOTION:
                mousePosition = renderer.windowToScreen({event.motion.x, event.motion.y});
                break;

            // Treat a button just like a key. We look at the position again,
            // because the first click after coming back from another program
            // may arrive before any movement does.
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
                mousePosition = renderer.windowToScreen({event.button.x, event.button.y});
                setKey(firstMouseButton + event.button.button, event.button.down);
                break;

            // Key-up events go to another program after we lose focus, so
            // without this the player would keep running.
            case SDL_EVENT_WINDOW_FOCUS_LOST: keysDown.clear(); break;

            // Ignore all other kinds of event, such as turning the mouse wheel.
            default: break;
        }
    }
}

// A press lasts for exactly one step of the game. See Engine::step().
void Input::endStep() { justPressed.clear(); }

}  // namespace eng
