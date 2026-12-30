// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/math/shapes.h
//
// Rectangles, colours, and our own collision test.
//
// All of these are plain data. They have no secrets to protect, so they are
// simple structs whose values anyone may read and change.

#ifndef LEAGUE_ENGINE_MATH_SHAPES_H_
#define LEAGUE_ENGINE_MATH_SHAPES_H_

// <cstdint> has whole numbers of an exact size, such as uint8_t.
// <optional> has std::optional, which is explained further down.
#include <cstdint>
#include <cstdlib>
#include <optional>

// Quotation marks mean one of our own files. The path starts from the folder of
// the whole project.
#include "engine/math/vec2.h"

namespace league {

// A rectangle of pixels in an image. (x, y) is the top-left corner.
//
// Images are measured in PIXELS, the tiny dots that make up a picture. In an
// image, x counts to the right and y counts DOWN from the top. We use a Rect to
// say which part of an image to draw, such as one tile from a sheet.
struct Rect {
  float x = 0, y = 0, w = 0, h = 0;
};

// A colour: a mix of red, green and blue light, plus "alpha", which is how
// solid it is, from 0 (invisible) to 255 (solid). The defaults make solid
// white.
//
// uint8_t is a whole number stored in 8 bits (one byte), so it can only
// hold 0 to 255. That is exactly the range a screen uses.
struct Color {
  uint8_t r = 255, g = 255, b = 255, a = 255;
};

// An axis-aligned box in the world, stored as a centre and half its size.
//
// "Axis-aligned" means the box is never tilted, which makes the arithmetic in
// Separation() below very simple. People often shorten it to AABB, for
// axis-aligned bounding box.
//
// Why store HALF the size? Because the edges are then easy to find: the right
// edge is center.x + half.x, and the left edge is center.x - half.x.
struct Box {
  Vec2 center;
  Vec2 half;
};

// Returns the shortest move that pushes `a` out of `b`, or nothing if the boxes
// do not overlap. This is the hand-written collision test from week 6. Pong
// uses it.
//
// A std::optional either holds a value or is empty. It is a clear way for a
// function to say "there may be no answer". The caller checks it with an if:
//
//     if (const auto push = Separation(ball, wall)) ball.center += *push;
//
// The star in *push takes the value out of the optional.
//
// "const Box&" means: lend me the box without copying it, and I promise not to
// change it. It is the usual way to pass anything bigger than a few numbers.
inline std::optional<Vec2> Separation(const Box& a, const Box& b) {
  // d is the way from b's middle to a's middle.
  const Vec2 d = a.center - b.center;

  // Think of the x direction alone. Two boxes just touch when the distance
  // between their middles equals both half widths added together. If the
  // distance is SMALLER than that, they overlap by the difference. std::abs
  // drops any minus sign, because here we care how far apart they are, not
  // which way.
  const float overlap_x = a.half.x + b.half.x - std::abs(d.x);
  const float overlap_y = a.half.y + b.half.y - std::abs(d.y);

  // Boxes only collide if they overlap in both directions at once. If there
  // is a gap in either one, there is no collision. "||" means "or", and
  // std::nullopt is the empty optional.
  if (overlap_x <= 0 || overlap_y <= 0) {
    return std::nullopt;
  }

  // To separate them, push along whichever direction needs the smaller move.
  // Something that lands on a floor overlaps it by a little in y, but by a
  // lot in x, so it is pushed up, and not sideways off the end of the floor.
  //
  // The sign matters too: if a is on the left of b (d.x is negative), it must
  // be pushed further left.
  if (overlap_x < overlap_y) {
    return Vec2{d.x < 0 ? -overlap_x : overlap_x, 0};
  }
  return Vec2{0, d.y < 0 ? -overlap_y : overlap_y};
}

}  // namespace league

#endif  // LEAGUE_ENGINE_MATH_SHAPES_H_
