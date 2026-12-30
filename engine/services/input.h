// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/input.h
//
// What is the player pressing?
//
// There are two different questions a game can ask:
// - down("right"):    is it being HELD? Good for walking.
// - pressed("jump"):  did it go down JUST NOW? Good for jumping, because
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

#include "math/vec2.h"
#include "services/renderer.h"

namespace league {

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

    // There is only one player, so there is only one Input. See window.h.
    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;

    // Chooses which keys set off an action. Key names are SDL's, such as
    // "Space", "Left", "A" or "Return". The mouse buttons are "Mouse Left",
    // "Mouse Right" and "Mouse Middle". This lets either one fire:
    //
    //     input.bind("shoot", {"X", "Mouse Left"});
    //
    // Returns false if one of the names does not exist. The others still work.
    bool bind(const std::string& action, const std::vector<std::string>& keys);

    // Returns true while the action is being held.
    bool down(const std::string& action) const;

    // Returns true only in the step when the action went down.
    bool pressed(const std::string& action) const;

    // Returns -1, 0 or 1. "horizontal" is right minus left, and "vertical" is
    // up minus down.
    float axis(const std::string& name) const;

    // Returns where the mouse is, in pixels from the top left corner of the
    // picture. That is right for buttons and menus. For a place in the world,
    // ask the camera to convert it:
    //
    //     const Vec2 target = world.camera().toWorld(services.input.mouse());
    Vec2 mouse() const { return mousePosition; }

    // Returns true once the player has closed the window or pressed Escape. The
    // main loop checks this to know when to stop.
    bool quit_requested() const { return quit; }

    // Asks the main loop to stop, as if the player had closed the window.
    void requestQuit() { quit = true; }

    // Returns the same as pressed(), and then forgets the press, so that nobody
    // else sees it. The engine uses it for its own keys, such as F1.
    bool consume(const std::string& action);

    // Forgets every press that may have come from the same keys as this action.
    // One mouse button can mean "click" to the game, "shoot" to a script, and
    // "inspect" to the engine. This lets the engine keep it for itself.
    void forgetKeysOf(const std::string& action);

    // Reads new events from the operating system. The engine calls this once
    // per frame. Games do not need to. The Renderer is needed for the mouse,
    // since it knows how the picture fits into the window.
    void poll(const Renderer& renderer);

    // Forgets the latest presses, so that each one is seen by one step only.
    // The engine calls this at the end of every step.
    void endStep();

    // Presses or releases an action without a keyboard. Tests use this.
    // simulate("jump", true) presses it, and simulate("jump", false) lets go.
    void simulate(const std::string& action, bool isDown);

    // Moves the mouse without a mouse, to a place in the picture.
    void simulateMouse(Vec2 pixel) { mousePosition = pixel; }

private:
    // Handles one key, or one mouse button, going down or coming up. poll()
    // calls it.
    void setKey(int key, bool isDown);

    // Read this type from the outside in: a map, from a name to a list of
    // numbers. SDL gives every key on the keyboard a number. For the buttons of
    // the mouse, we make up our own. See input.cc.
    std::map<std::string, std::vector<int>> bindings;

    // Which keys, and which pretend actions, are being held at the moment.
    std::set<int> keysDown;
    std::set<std::string> simulatedDown;

    // Actions that went down since the last step. endStep() empties this.
    std::set<std::string> justPressed;
    Vec2 mousePosition;
    bool quit = false;
};

}  // namespace league

#endif  // LEAGUE_ENGINE_SERVICES_INPUT_H_
