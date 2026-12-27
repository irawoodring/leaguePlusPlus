// window.hpp: the window that the game appears in.
//
// This is our first CLASS, and it shows the most
// important idea in the engine:
//
//     A RESOURCE HAS ONE OWNER, AND THE OWNER CLEANS IT UP.
//
// A window is borrowed from the operating system, and must be given
// back. In C++ we do that with a pair of special functions. The
// CONSTRUCTOR runs when an object is made, and the DESTRUCTOR runs
// when it goes away. Opening in one and closing in the other means we
// can never forget to close it.
//
// You will see this called RAII, for "resource acquisition is
// initialization". It is a famously bad name for a good idea. Look for
// the same pattern in Texture, Renderer, Audio and Physics.

#pragma once
#include <string>

// SDL is the library that talks to the operating system for us, so that
// the same code works on Windows, macOS and Linux.
//
// This line is a FORWARD DECLARATION. It says "a type with this name
// exists", and nothing more. That is enough to hold a pointer to one.
struct SDL_Window;  // Declared, not included: SDL stays out of our headers.

namespace eng {

// A class is like a struct, except that its contents are private unless
// we say otherwise. Use a class when an object has rules to protect. Use
// a struct for plain data, like Vec2.
//
// Owns the operating-system window. Starts SDL, and shuts it down at the end,
// so the Window must be the first thing created and the last destroyed.
class Window {
public:
    // The constructor. It has the same name as the
    // class, and no return type.
    //
    // Everything after "public:" may be used by other code.
    // A headless window never appears on screen. Tests use it.
    Window(const std::string& title, int width, int height, bool headless);

    // The destructor. It is named with a ~ and runs automatically.
    // You never call it yourself.
    ~Window();

    // These two lines forbid COPYING. If a Window could be copied, two
    // objects would hold the same real window, and both would try to
    // close it. "= delete" turns that mistake into an error when
    // compiling, not a crash when playing.
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // The star makes this a POINTER: it holds the address of
    // something, rather than the thing itself. The Renderer
    // needs this one in order to draw.
    //
    // "const" after the brackets promises that calling the function
    // does not change the Window.
    SDL_Window* handle() const { return window; }
    int width() const { return w; }
    int height() const { return h; }
    bool isHeadless() const { return hidden; }

private:
    // nullptr means "points at nothing". It is the safe
    // starting value for a pointer.
    //
    // Only the functions of this class may touch what is below.
    // Other code cannot swap the window for another, or change
    // the size without us knowing.
    SDL_Window* window = nullptr;
    int w, h;
    bool hidden;
};

}  // namespace eng
