// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/input.hpp
//
// What is the player pressing?
//
// There are two different questions a game can ask:
// - down("right"):    is it being HELD? Good for walking.
// - pressed("jump"):  did it go down JUST NOW? Good for jumping, because
//                     holding the button should not jump again and again.

#pragma once

// Three CONTAINERS from the C++ library, which hold many values at once:
// - std::vector is a list, in order. This is the one you will use most.
// - std::map finds a value by its key, like looking up a word in a dictionary.
// - std::set only remembers which things are in it, and never twice.
#include <map>
#include <set>
#include <string>
#include <vector>

namespace eng {

// Tells a game what the player is doing. Games ask about actions ("jump"), not
// keys, so the controls are easy to change in one place. Example:
//
//     if (input.pressed("jump")) velocity.y = 14;
//
// It also lets the tests "press" an action with no keyboard at all.
class Input {
public:
    // Sets up the default controls. This is a constructor with no parameters.
    Input();

    // Chooses which keys set off an action. Key names are SDL's, such as
    // "Space", "Left", "A" or "Return". This lets either key fire:
    //
    //     input.bind("shoot", {"X", "Left Ctrl"});
    void bind(const std::string& action, const std::vector<std::string>& keys);

    // Returns true while the action is being held.
    bool down(const std::string& action) const;

    // Returns true only in the step when the action went down.
    bool pressed(const std::string& action) const;

    // Returns -1, 0 or 1. "horizontal" is right minus left, and "vertical" is
    // up minus down.
    float axis(const std::string& name) const;

    // Returns true once the player has closed the window or pressed Escape. The
    // main loop checks this to know when to stop.
    bool quitRequested() const { return quit; }

    // Asks the main loop to stop, as if the player had closed the window.
    void requestQuit() { quit = true; }

    // Reads new events from the operating system. The engine calls this once
    // per frame. Games do not need to.
    void poll();

    // Forgets the latest presses, so that each one is seen by one step only.
    // The engine calls this at the end of every step.
    void endStep();

    // Presses or releases an action without a keyboard. Tests use this.
    // simulate("jump", true) presses it, and simulate("jump", false) lets go.
    void simulate(const std::string& action, bool isDown);

private:
    // Handles one key going down or coming up. poll() calls it.
    void setKey(int key, bool isDown);

    // Read this type from the outside in: a map, from a name to a list of
    // numbers. SDL gives every key on the keyboard a number.
    std::map<std::string, std::vector<int>> bindings;

    // Which keys, and which pretend actions, are being held at the moment.
    std::set<int> keysDown;
    std::set<std::string> simulatedDown;

    // Actions that went down since the last step. endStep() empties this.
    std::set<std::string> justPressed;
    bool quit = false;
};

}  // namespace eng
