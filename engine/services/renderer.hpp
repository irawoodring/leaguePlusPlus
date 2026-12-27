// renderer.hpp: draws everything you see.
//
// A game is like a flip book. Many times a second we wipe the
// page, draw everything in its new place, and show the result.
// Each page is a FRAME. The Renderer is the pen: it draws, but
// does not decide what should be drawn.
//
// TWO WAYS OF MEASURING
// The world uses metres, with y pointing up, as in mathematics. The
// screen uses pixels, with y pointing DOWN from the top left
// corner, as computers have always done. Mixing them up is a very
// common mistake. So only this class converts between them, and
// everything else works in metres.

#pragma once

// For std::unique_ptr, which is explained further down.
#include <memory>
#include <string>

#include "math/shapes.hpp"
#include "services/texture.hpp"

struct SDL_Renderer;

namespace eng {

// A forward declaration, as in window.hpp. We only refer to a Window
// here, so the compiler does not need to know its details yet.
class Window;

// The camera decides which part of the world is on the screen. Moving it
// to the right makes everything seem to slide to the left.
struct Camera {
    Vec2 center;
    Vec2 previousCenter;       // where it was one step ago, for smooth drawing
    float pixelsPerUnit = 64;  // zoom: how many pixels one metre covers
};

// This class owns SDL's renderer, so it cannot be copied. The comments in
// window.hpp explain the constructor, destructor and "= delete" lines.
//
// Draws to the window. "World" functions take metres and use the camera.
// "Screen" functions take pixels from the top-left corner, for text and menus.
class Renderer {
public:
    explicit Renderer(const Window& window);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Call begin() first, then draw things, and then call
    // present(). Drawing goes onto a hidden page, and present()
    // shows it all at once. Otherwise you would see the picture
    // flicker as it was being drawn.
    void begin(Color background);
    void present();
    void setCamera(const Camera& c) { camera = c; }

    // Parameters with "= something" are optional. If you leave them out,
    // that value is used. So the simplest call only needs the first four.
    //
    // --- World ---
    void drawTexture(const Texture& texture, Rect source, Vec2 center, Vec2 size,
                     float rotation = 0, bool flipX = false, Color tint = {});

    // These need no picture. They are useful for simple games, and for
    // seeing what is going on when you are hunting a bug.
    void fillBox(Vec2 center, Vec2 size, Color color, float rotation = 0);
    void drawLine(Vec2 from, Vec2 to, Color color);
    void drawCircle(Vec2 center, float radius, Color color);

    // For things that stay put when the camera moves, such as the
    // score. The font is the one built into SDL. It is tiny (8 by
    // 8 pixels), so we enlarge it.
    //
    // --- Screen ---
    void drawText(Vec2 pixel, const std::string& text, float scale = 2, Color color = {});
    void fillScreenRect(Rect pixels, Color color);

    // How wide the text will be, in pixels, which you need in order to
    // centre it. "static" means that it belongs to the class, and not to
    // one Renderer. You can call it without having one:
    // Renderer::textWidth("Hi", 2).
    static float textWidth(const std::string& text, float scale);

    // The size of the picture in pixels. It never changes during a game.
    Vec2 screenSize() const { return size; }

    // A std::unique_ptr is a pointer that OWNS what it points to, and
    // deletes it automatically when it goes away. Returning one says
    // clearly: "this is yours now, and nobody else has it".
    //
    // Returns a bright checkerboard if the file cannot be loaded, so a missing
    // image is easy to see but does not stop the game.
    std::unique_ptr<Texture> loadTexture(const std::string& path);

    // Saves what has been drawn as a picture.
    // Returns false if that fails.
    bool saveScreenshot(const std::string& path);

private:
    // The one function that knows about both ways of measuring.
    Vec2 worldToScreen(Vec2 p) const;

    SDL_Renderer* renderer = nullptr;
    std::unique_ptr<Texture> white;  // tinted and stretched to draw solid boxes

    // The camera for the picture being drawn now, and the size
    // of the picture in pixels. The underlying window may be
    // larger: SDL stretches the result.
    Camera camera;
    Vec2 size;
};

}  // namespace eng
