// input.hpp: what is the player pressing?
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

// Because a game never mentions a real key, the controls can be
// changed in one place. It also lets the tests "press" an
// action with no keyboard at all.
//
// Games ask about actions ("jump"), not keys, so controls are easy to change.
class Input {
public:
    // A constructor with no parameters.
    Input();  // sets up the default controls

    // Example: bind("shoot", {"X", "Left Ctrl"}) lets either key fire.
    //
    // Key names are SDL's, such as "Space", "Left", "A" or "Return".
    void bind(const std::string& action, const std::vector<std::string>& keys);

    bool down(const std::string& action) const;     // held right now
    bool pressed(const std::string& action) const;  // went down this step
    // "horizontal" is right minus left, "vertical" is up minus down: -1, 0 or 1.
    float axis(const std::string& name) const;

    // True once the player has closed the window or pressed Escape. The
    // main loop checks this to know when to stop.
    bool quitRequested() const { return quit; }
    void requestQuit() { quit = true; }

    // The engine calls these.
    void poll();     // once per frame: read events from the operating system
    void endStep();  // once per fixed step: each press is seen by one step only

    // simulate("jump", true) presses it, and
    // simulate("jump", false) lets go.
    //
    // Presses or releases an action without a keyboard. Tests use this.
    void simulate(const std::string& action, bool isDown);

private:
    // Handles one key going down or coming up. poll() calls it.
    void setKey(int key, bool isDown);

    // Read this type from the outside in: a map, from a name to a list of
    // numbers. SDL gives every key on the keyboard a number.
    std::map<std::string, std::vector<int>> bindings;

    // Which keys, and which pretend actions, are
    // being held at the moment.
    std::set<int> keysDown;
    std::set<std::string> simulatedDown;

    // Actions that went down since the last step. endStep() empties this.
    std::set<std::string> justPressed;
    bool quit = false;
};

}  // namespace eng
