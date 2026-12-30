// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/math/vec2.h
//
// A 2D vector, the most used type in the whole engine.
//
// START READING HERE. This is the smallest useful file, so it is also where the
// basic ideas of C++ are explained. Later files assume you have met them.
//
// WHAT IS A VECTOR?
// A pair of numbers, x and y. We use the same type for three different things:
// - a position:   "the player is at (3, 2)"
// - a direction:  "that way is (1, 0)", which means right
// - a velocity:   "moving at (0, -5)", which means falling at 5 metres a second
//
// WHAT IS A .h FILE?
// A "header". It tells other files what exists. A file that wants vectors
// writes #include "engine/math/vec2.h", and the compiler pastes this text
// there.

// THE INCLUDE GUARD
// The next two lines, and the #endif at the very end, make sure that this file
// is pasted at most once into each .cc file. Without them, two includes of the
// same header would define Vec2 twice, which is an error.
//
// #ifndef means "if this name is not defined". The first time, it is not. So
// the compiler reads on, and #define defines the name. The second time, the
// name exists, and everything up to #endif is skipped.
//
// Every header needs a name of its own, so we make it from the file's path. If
// you copy a header, change the name in all three places! Otherwise the
// compiler skips the copy, and then complains that your new type does not
// exist.
//
// In other projects you may see "#pragma once" instead. It does the same in one
// line. It is not part of the C++ standard, but nearly every compiler knows it.
#ifndef LEAGUE_ENGINE_MATH_VEC2_H_
#define LEAGUE_ENGINE_MATH_VEC2_H_

// Angle brackets mean a file that comes with C++ itself. <cmath> has the
// mathematical functions, such as std::sqrt, std::cos and std::sin.
#include <cmath>

// A namespace is a surname for our code. The full name of this type is
// league::Vec2, so it can never be confused with somebody else's Vec2.
namespace league {

// A 2D point or direction. World units are metres, and +y points up.
//
// A struct groups several values into one new type. After this, "Vec2" can be
// used just like "int" or "float":
//
//     Vec2 position{3, 2};
//     position.x = 4;
struct Vec2 {
  // "float" is a number with a fractional part, such as 1.5. The "= 0" is the
  // value it gets if we do not give one. Always give one! A variable that was
  // never set holds random leftovers from memory, which makes baffling bugs.
  float x = 0;
  float y = 0;

  // Each of these changes this vector in place, and returns it.
  //
  // OPERATOR OVERLOADING: we may teach C++ what "+=" means for our own type.
  // So "a += b" calls this function with "o" (for "other") set to b.
  //
  // "Vec2&" is a REFERENCE: another name for an existing variable, not a
  // copy. "*this" is the object we were called on. Returning a reference to
  // it is the custom, and lets people write chains such as (a += b) *= 2.
  Vec2& operator+=(Vec2 o) {
    x += o.x;
    y += o.y;
    return *this;
  }
  Vec2& operator-=(Vec2 o) {
    x -= o.x;
    y -= o.y;
    return *this;
  }
  Vec2& operator*=(float s) {
    x *= s;
    y *= s;
    return *this;
  }
};

// Returns the sum, or the difference, of two vectors. Both a and b are left
// alone. With these, moving something reads like the formula in a physics book:
//
//     position = position + velocity * time;
//
// "inline" is needed on functions written in a header. The header is pasted
// into many .cc files, and "inline" says that the repeats are all the same
// function, and not a mistake.
inline Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }

// Returns a vector that faces the opposite way. With only one parameter, this
// is the minus sign in "-v".
inline Vec2 operator-(Vec2 v) { return {-v.x, -v.y}; }

// Returns the vector made longer or shorter by a number. We write it twice so
// that both "v * 2" and "2 * v" work.
inline Vec2 operator*(Vec2 v, float s) { return {v.x * s, v.y * s}; }
inline Vec2 operator*(float s, Vec2 v) { return v * s; }

// Returns the dot product. It tells you how much two directions agree: positive
// if they point roughly the same way, zero at a right angle, and negative if
// opposed.
inline float Dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }

// Returns how long the vector is.
//
// This is Pythagoras: the long side of a right-angled triangle is sqrt(x*x +
// y*y). The dot product of v with itself is exactly that x*x + y*y.
inline float Length(Vec2 v) { return std::sqrt(Dot(v, v)); }

// Returns a vector that is exactly 1 long and points the same way as `v`.
// Returns zero for a zero vector, rather than dividing by zero.
//
// That is useful when you know WHICH WAY to go, and want to choose the speed
// separately:
//
//     velocity = Normalize(target - position) * speed;
inline Vec2 Normalize(Vec2 v) {
  // "const" promises that this value never changes. Use it whenever you can:
  // the compiler then catches accidental changes, and readers have less to
  // track.
  const float len = Length(v);

  // "condition ? a : b" is a short if/else that gives back a value. Here it
  // avoids dividing by zero. "Vec2{}" is a vector with its defaults: (0, 0).
  return len > 0 ? v * (1.0f / len) : Vec2{};
}

// Returns a point part of the way from a to b. t = 0 gives a, t = 1 gives b,
// and t = 0.5 gives the point half way. "Lerp" is short for linear
// interpolation.
inline Vec2 Lerp(Vec2 a, Vec2 b, float t) { return a + (b - a) * t; }

// Returns `v` turned counter-clockwise around (0, 0). The angle is in radians.
//
// RADIANS are another unit for angles, as metres and feet are both units for
// length. A half turn is 180 degrees, or pi radians (about 3.14). The formula
// comes from trigonometry.
inline Vec2 Rotate(Vec2 v, float angle) {
  const float c = std::cos(angle), s = std::sin(angle);

  // We may leave out the word Vec2 here. The compiler knows this function
  // returns one, so {something, something} is enough to build it.
  return {v.x * c - v.y * s, v.x * s + v.y * c};
}

}  // namespace league

#endif  // LEAGUE_ENGINE_MATH_VEC2_H_
