// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/services/renderer.cc
//
// Does the drawing, by asking SDL.
//
// If this is your first look, read ToScreen() and DrawTexture() first.
// They are the heart of it. The rest is mostly passing requests on to SDL.

#include "engine/services/renderer.h"

#include <SDL3/SDL.h>

// <numbers> has mathematical constants, such as pi.
#include <cmath>
#include <memory>
#include <numbers>
#include <stdexcept>
#include <string>

// Our own headers come last, after the libraries. The order makes no difference
// to the program, but a fixed habit makes files easier to scan.
#include "engine/math/shapes.h"
#include "engine/math/vec2.h"
#include "engine/platform/log.h"
#include "engine/platform/window.h"
#include "engine/services/texture.h"

namespace league {

// Texture is so small that it shares this file. The part after the colon stores
// the pointer, and the empty { } means there is nothing else to do.
Texture::Texture(SDL_Texture* t) : texture_(t) {}
Texture::~Texture() { SDL_DestroyTexture(texture_); }

// Makes a small checkerboard. If both colours match, it is a solid square.
//
// "static" in front of an ordinary function means "only for use in this file".
// It keeps small helpers from cluttering up the rest of the program.
static std::unique_ptr<Texture> MakeChecker(SDL_Renderer* renderer, Color a,
                                            Color b) {
  // A SURFACE is a picture in ordinary memory, where we can set single
  // pixels. A texture is a picture on the graphics card, where it is fast to
  // draw. We paint on a surface first, and then turn it into a texture.
  //
  // RGBA32 means four bytes for each pixel: red, green, blue and alpha.
  SDL_Surface* surface = SDL_CreateSurface(2, 2, SDL_PIXELFORMAT_RGBA32);

  // We cannot go on without it, and this function does not know what to do
  // about that. So it reports the problem to whoever called it.
  if (!surface) {
    throw std::runtime_error(SDL_GetError());
  }

  // One loop inside another visits every pixel, row by row.
  for (int y = 0; y < 2; ++y) {
    for (int x = 0; x < 2; ++x) {
      // "%" gives the remainder of a division, so (x + y) % 2 is 0 or 1,
      // for even or odd. Neighbouring pixels always differ, which makes
      // the chessboard.
      const Color c = (x + y) % 2 == 0 ? a : b;
      SDL_WriteSurfacePixel(surface, x, y, c.r, c.g, c.b, c.a);
    }
  }

  // Copy the picture to the graphics card.
  SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);

  // The surface has been copied, so it is no longer needed. Forgetting this
  // would be a MEMORY LEAK: memory that is never given back.
  SDL_DestroySurface(surface);
  if (!texture) {
    throw std::runtime_error(SDL_GetError());
  }

  // "Nearest" keeps the pixels as sharp squares when the picture is enlarged.
  // The alternative blurs them together.
  SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

  // Makes a Texture object, and a unique_ptr that owns it, in one go.
  return std::make_unique<Texture>(texture);
}

// static_cast<float>(...) turns a whole number into a float. We write it out to
// show that the change of type is deliberate.
Renderer::Renderer(const Window& window)
    : size_{static_cast<float>(window.width()),
            static_cast<float>(window.height())} {
  // Passing nullptr as the name lets SDL choose the best way to draw on this
  // computer: Metal on a Mac, Direct3D on Windows, and so on.
  renderer_ = SDL_CreateRenderer(window.handle(), nullptr);

  // Without a renderer there is no game at all, so give up with a clear
  // message. SDL_GetError() explains what the last problem was.
  if (!renderer_) {
    throw std::runtime_error(std::string("Could not create a renderer: ") +
                             SDL_GetError());
  }

  // This is called VSYNC. It stops the picture tearing in half when it
  // changes while the screen is being updated. It also stops us from drawing
  // thousands of pictures a second that nobody could see.
  //
  // Wait for the screen before showing each picture, unless there is no
  // screen.
  SDL_SetRenderVSync(renderer_, window.headless() ? 0 : 1);

  // Lets see-through colours mix with whatever is behind them.
  SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);

  // "Letterbox" adds black bars if the window has a different shape, rather
  // than stretching everything out of proportion.
  //
  // Games always draw at one size. SDL scales that to fit the real window.
  SDL_SetRenderLogicalPresentation(renderer_, window.width(), window.height(),
                                   SDL_LOGICAL_PRESENTATION_LETTERBOX);

  // Two {} make two default colours, which are both white. So this
  // "chessboard" is simply a white square.
  white_ = MakeChecker(renderer_, {}, {});
}

// reset() deletes what a unique_ptr owns right now, without waiting for the end
// of this function.
Renderer::~Renderer() {
  white_.reset();  // Textures must be freed before the renderer that made them.
  SDL_DestroyRenderer(renderer_);
}

// SDL works like a painter: first choose a colour, and then use it. Here that
// fills the whole picture, which wipes away the previous frame.
void Renderer::Begin(Color c) {
  SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, 255);
  SDL_RenderClear(renderer_);
}

// Everything so far was drawn on a hidden page. This shows it.
void Renderer::Present() { SDL_RenderPresent(renderer_); }

// Three steps turn a place in the world into a place on the screen:
// - subtract the camera, to get the distance from the middle of the view
// - multiply by the zoom, to turn metres into pixels
// - add half the screen, because the camera looks at the middle, and not at
//   the corner
//
// Notice "+ d.x" but "- d.y". That minus sign turns y the other way up.
//
// The world has +y up and its origin anywhere. The screen has +y down and its
// origin at the top left. This function and the next are the only places that
// know both.
Vec2 Camera::ToScreen(Vec2 metres) const {
  // See how close this is to the explanation above? That is the reward for
  // teaching C++ how to subtract and multiply vectors.
  const Vec2 d = (metres - center) * pixels_per_unit;
  return {screen_size.x / 2 + d.x, screen_size.y / 2 - d.y};
}

// The way back: undo the same three steps, in the opposite order. It is like
// shoes and socks. You put the socks on first, but take them off last.
Vec2 Camera::ToWorld(Vec2 pixels) const {
  const Vec2 d{pixels.x - screen_size.x / 2, screen_size.y / 2 - pixels.y};

  // Multiplying by 1 / zoom is the same as dividing by the zoom.
  return center + d * (1 / pixels_per_unit);
}

// SDL did the stretching, so SDL knows how to undo it. It puts its two answers
// into "x" and "y", which is why we give it their addresses.
Vec2 Renderer::WindowToScreen(Vec2 p) const {
  float x = p.x, y = p.y;
  SDL_RenderCoordinatesFromWindow(renderer_, p.x, p.y, &x, &y);
  return {x, y};
}

// Copies part of an image ("source", in pixels) to a place in the world
// ("center" and "box_size", in metres).
void Renderer::DrawTexture(const Texture& texture, Rect source, Vec2 center,
                           Vec2 box_size, float rotation, bool flip_x,
                           Color tint) {
  // Up is +y in the world, so the TOP left corner has a plus sign for y.
  Vec2 top_left =
      camera_.ToScreen(center + Vec2{-box_size.x / 2, box_size.y / 2});
  Vec2 bottom_right =
      camera_.ToScreen(center + Vec2{box_size.x / 2, -box_size.y / 2});

  // Without this, one tile might end at pixel 63.6 and the next begin at
  // 63.7. Rounding both to 64 closes the gap. We leave tilted pictures alone,
  // because rounding would make them wobble as they turn.
  if (rotation == 0) {
    // Whole pixels stop thin gaps appearing between neighbouring tiles.
    top_left = {std::round(top_left.x), std::round(top_left.y)};
    bottom_right = {std::round(bottom_right.x), std::round(bottom_right.y)};
  }

  // SDL has its own rectangle type, so we copy our values into it. The size
  // is found by subtracting one corner from the other.
  const SDL_FRect src{source.x, source.y, source.w, source.h};

  // "src" and "dst" are common short names for "source" and "destination".
  const SDL_FRect dst{top_left.x, top_left.y, bottom_right.x - top_left.x,
                      bottom_right.y - top_left.y};

  // Tinting multiplies the picture's colours by the tint. White changes
  // nothing. Red keeps only the red part, which makes a nice "ouch" effect.
  SDL_SetTextureColorMod(texture.handle(), tint.r, tint.g, tint.b);
  SDL_SetTextureAlphaMod(texture.handle(), tint.a);

  // Here is another difference in convention. We turn the angle into degrees,
  // and the minus sign swaps the direction of turning.
  //
  // SDL measures clockwise in degrees. We use counter-clockwise radians.
  const double degrees = -rotation * 180.0 / std::numbers::pi;

  // A source with no width means "use the whole image", which SDL asks for
  // with nullptr. The nullptr further on means "turn around the middle".
  SDL_RenderTextureRotated(
      renderer_, texture.handle(), source.w > 0 ? &src : nullptr, &dst, degrees,
      nullptr, flip_x ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

// A neat trick: a coloured box is just a white square, stretched and tinted. We
// get rotation for free, because DrawTexture() already does it.
void Renderer::FillBox(Vec2 center, Vec2 box_size, Color color,
                       float rotation) {
  DrawTexture(*white_, {}, center, box_size, rotation, false, color);
}

// We may define two variables in one line, if they have the same type.
void Renderer::DrawLine(Vec2 from, Vec2 to, Color c) {
  const Vec2 a = camera_.ToScreen(from), b = camera_.ToScreen(to);

  // As in Begin(): first choose the colour, and then draw with it.
  SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a);
  SDL_RenderLine(renderer_, a.x, a.y, b.x, b.y);
}

// Screens cannot draw a perfect circle. Twenty short lines in a ring look close
// enough.
void Renderer::DrawCircle(Vec2 center, float radius, Color color) {
  // "constexpr" is a constant that is worked out while compiling, so it costs
  // nothing when the game runs. A full turn is 2 * pi radians.
  constexpr int kSegments = 20;

  // The angle between one point and the next.
  constexpr float kTurn = 2 * std::numbers::pi_v<float> / kSegments;

  // Each line joins one point on the rim to the next. Rotate() spins the
  // point (radius, 0) around to where we want it.
  for (int i = 0; i < kSegments; ++i) {
    DrawLine(center + Rotate({radius, 0}, kTurn * static_cast<float>(i)),
             center + Rotate({radius, 0}, kTurn * static_cast<float>(i + 1)),
             color);
  }
}

// SDL's font has one size. To get larger text, we enlarge everything, draw, and
// then go back to normal. While it is enlarged, positions are enlarged too, so
// we divide by the scale to cancel that out.
void Renderer::DrawText(Vec2 pixel, const std::string& text, float scale,
                        Color c) {
  SDL_SetRenderScale(renderer_, scale, scale);
  SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a);

  // SDL is written in C, so it needs c_str(), the C version of our text.
  SDL_RenderDebugText(renderer_, pixel.x / scale, pixel.y / scale,
                      text.c_str());
  SDL_SetRenderScale(renderer_, 1, 1);
}

// Every letter has the same width, so this is a simple multiplication.
float Renderer::TextWidth(const std::string& text, float scale) {
  return static_cast<float>(text.size()) * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE *
         scale;
}

// This one works directly in pixels, and ignores the camera. The "&rect" means
// "the address of rect", because SDL wants a pointer.
void Renderer::FillScreenRect(Rect r, Color c) {
  const SDL_FRect rect{r.x, r.y, r.w, r.h};
  SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a);
  SDL_RenderFillRect(renderer_, &rect);
}

// The file is read into a surface, and then copied to the graphics card.
std::unique_ptr<Texture> Renderer::LoadTexture(const std::string& path) {
  SDL_Surface* surface = SDL_LoadSurface(path.c_str());  // PNG or BMP

  // A wrong file name is a very common mistake. Stopping the whole game for
  // it would be harsh, so we complain in the log and carry on with a bright
  // pink chessboard, which is hard to miss.
  if (!surface) {
    LogError("Could not load image " + path + ": " + SDL_GetError());
    return MakeChecker(renderer_, {255, 0, 255, 255}, {0, 0, 0, 255});
  }
  SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer_, surface);
  SDL_DestroySurface(surface);
  if (!texture) {
    throw std::runtime_error(SDL_GetError());
  }
  SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);  // crisp pixel art
  return std::make_unique<Texture>(texture);
}

// "&&" means "and". C++ stops as soon as it knows the answer: if there is no
// surface, it does not even try to save it.
bool Renderer::SaveScreenshot(const std::string& path) {
  // Copy what has been drawn back from the graphics card, and save it as a
  // PNG.
  SDL_Surface* surface = SDL_RenderReadPixels(renderer_, nullptr);
  const bool ok = surface && SDL_SavePNG(surface, path.c_str());
  if (!ok) {
    LogError("Could not save " + path + ": " + SDL_GetError());
  }

  // This is safe even if surface is null. SDL checks for us.
  SDL_DestroySurface(surface);

  // true if the picture was saved, and false if it was not.
  return ok;
}

}  // namespace league
