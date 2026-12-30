// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/test_math.cc
//
// Checks our vectors, and the hand-written collision test.
//
// HOW TO READ A TEST
// Each one sets something up, does something with it, and checks the result.
// Choose numbers for which you can work out the right answer yourself.

#include <numbers>

#include "engine/math/shapes.h"
#include "engine/math/vec2.h"
#include "tests/check.h"

// The names that we use from the engine. See pong.cc for an explanation.
using league::Box;
using league::Length;
using league::Normalize;
using league::Rotate;
using league::Separation;
using league::Vec2;

namespace {

// The famous triangle with sides of 3, 4 and 5.
LEAGUE_TEST(Math, Vectors) {
  LEAGUE_CHECK_NEAR(Length({3, 4}), 5, 1e-6f);

  // After normalizing, the length must be 1, whatever it was before.
  LEAGUE_CHECK_NEAR(Length(Normalize({3, 4})), 1, 1e-6f);

  // Special cases are where mistakes hide. NaN means "not a number", which is
  // what you get from dividing zero by zero. It spreads to everything it
  // touches.
  LEAGUE_CHECK(Normalize({0, 0}).x == 0);  // and not NaN

  // A quarter turn of "right" gives "up". 1e-6f is 0.000001, a tiny
  // tolerance.
  const Vec2 up = Rotate({1, 0}, std::numbers::pi_v<float> / 2);
  LEAGUE_CHECK_NEAR(up.x, 0, 1e-6f);
  LEAGUE_CHECK_NEAR(up.y, 1, 1e-6f);
}

// A wall from -1 to 1, both ways.
LEAGUE_TEST(Math, SeparationUsesTheShortestPush) {
  const Box wall{{0, 0}, {1, 1}};

  // Far away, and then exactly side by side. Neither is a collision.
  LEAGUE_CHECK(!Separation({{3, 0}, {1, 1}}, wall));
  LEAGUE_CHECK(
      !Separation({{2, 0}, {1, 1}}, wall));  // touching is not overlapping

  // A little to the right of the wall's middle, so it is pushed out to the
  // right, and not up or down.
  const auto right = Separation({{1.5f, 0.2f}, {1, 1}}, wall);
  LEAGUE_CHECK(right && right->y == 0);
  LEAGUE_CHECK_NEAR(right->x, 0.5f, 1e-5f);

  // Below it, so it is pushed down.
  const auto down = Separation({{0.2f, -1.5f}, {1, 1}}, wall);
  LEAGUE_CHECK(down && down->x == 0);
  LEAGUE_CHECK_NEAR(down->y, -0.5f, 1e-5f);
}

}  // namespace
