// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/renderer.hpp
//
// Draws everything you see.
//
// A game is like a flip book. Many times a second we wipe the page, draw
// everything in its new place, and show the result. Each page is a FRAME. The
// Renderer is the pen: it draws, but does not decide what should be drawn.
//
// TWO WAYS OF MEASURING
// The world uses metres, with y pointing up, as in mathematics. The screen uses
// pixels, with y pointing DOWN from the top left corner, as computers have
// always done. Mixing them up is a very common mistake. So only the Camera
// converts between them, and everything else works in metres.

#ifndef LEAGUE_ENGINE_SERVICES_RENDERER_HPP_
#define LEAGUE_ENGINE_SERVICES_RENDERER_HPP_

// For std::unique_ptr, which is explained further down.
#include <memory>
#include <string>

#include "math/shapes.hpp"
#include "services/texture.hpp"

struct SDL_Renderer;

namespace eng {

// A forward declaration, as in window.hpp. We only refer to a Window here, so
// the compiler does not need to know its details yet.
class Window;

// Decides which part of the world is on the screen. Moving the camera to the
// right makes everything seem to slide to the left.
struct Camera {
    Vec2 center;
    Vec2 previousCenter;       // where it was one step ago, for smooth drawing
    float pixelsPerUnit = 64;  // zoom: how many pixels one metre covers
    Vec2 screenSize{1280, 720};  // in pixels. The Engine fills in the real one.

    // Converts a place in the world (metres) into a place on the screen
    // (pixels).
    Vec2 toScreen(Vec2 metres) const;

    // Converts a place on the screen into a place in the world. This tells you
    // what the mouse is pointing at:
    //
    //     const Vec2 target = world.camera.toWorld(services.input.mouse());
    Vec2 toWorld(Vec2 pixels) const;
};

// Draws to the window. "World" functions take metres and use the camera.
// "Screen" functions take pixels from the top-left corner, for text and menus.
// Every frame follows the same pattern:
//
//     renderer.begin(background);
//     ...  // Draw things here.
//     renderer.present();
//
// This class owns SDL's renderer, so it cannot be copied. The comments in
// window.hpp explain the constructor, destructor and "= delete" lines.
class Renderer {
public:
    // Gets ready to draw to this window, which must outlive the Renderer.
    // Throws std::runtime_error if that fails.
    explicit Renderer(const Window& window);

    // Frees everything that the constructor made.
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Starts a new frame, by filling the picture with one colour.
    void begin(Color background);

    // Shows the finished frame.
    //
    // Drawing goes onto a hidden page, and present() shows it all at once.
    // Otherwise you would see the picture flicker as it was being drawn.
    void present();

    // Chooses the view for all the World functions that are called after this.
    void setCamera(const Camera& c) { camera = c; }

    // --- World: positions and sizes are in metres. ---
    //
    // Draws part of a texture, stretched to `size` and centred on `center`.
    // `source` is the part to use, in pixels. `rotation` is in radians, and
    // `tint` multiplies the picture's colours.
    //
    // Parameters with "= something" are optional. If you leave them out, that
    // value is used. So the simplest call only needs the first four.
    void drawTexture(const Texture& texture, Rect source, Vec2 center, Vec2 size,
                     float rotation = 0, bool flipX = false, Color tint = {});

    // Draw simple shapes that need no picture. They are useful for simple
    // games, and for seeing what is going on when you are hunting a bug.
    void fillBox(Vec2 center, Vec2 size, Color color, float rotation = 0);
    void drawLine(Vec2 from, Vec2 to, Color color);
    void drawCircle(Vec2 center, float radius, Color color);

    // --- Screen: positions and sizes are in pixels. ---
    //
    // Draws text, with its top-left corner at `pixel`. It stays put when the
    // camera moves, which is right for a score. The font is the one built into
    // SDL. It is tiny (8 by 8 pixels), so `scale` enlarges it.
    void drawText(Vec2 pixel, const std::string& text, float scale = 2, Color color = {});

    // Fills a rectangle on the screen, for example behind a message.
    void fillScreenRect(Rect pixels, Color color);

    // Returns how wide the text will be, in pixels, which you need in order to
    // centre it.
    //
    // "static" means that it belongs to the class, and not to one Renderer. You
    // can call it without having one: Renderer::textWidth("Hi", 2).
    static float textWidth(const std::string& text, float scale);

    // Returns the size of the picture in pixels. It never changes during a
    // game.
    Vec2 screenSize() const { return size; }

    // Converts a place in the window into a place in the picture. They differ
    // when the player has made the window larger, or when there are black bars
    // beside the picture. The Input uses this for the mouse.
    Vec2 windowToScreen(Vec2 p) const;

    // Loads a picture from a file. If that fails, it returns a bright
    // checkerboard, so a missing image is easy to see but does not stop the
    // game.
    //
    // A std::unique_ptr is a pointer that OWNS what it points to, and deletes
    // it automatically when it goes away. Returning one says clearly: "this is
    // yours now, and nobody else has it".
    std::unique_ptr<Texture> loadTexture(const std::string& path);

    // Saves what has been drawn as a picture. Returns false if that fails.
    bool saveScreenshot(const std::string& path);

private:
    SDL_Renderer* renderer = nullptr;
    std::unique_ptr<Texture> white;  // tinted and stretched to draw solid boxes

    // The camera for the picture being drawn now, and the size of the picture
    // in pixels. The underlying window may be larger: SDL stretches the result.
    Camera camera;
    Vec2 size;
};

}  // namespace eng

#endif  // LEAGUE_ENGINE_SERVICES_RENDERER_HPP_
