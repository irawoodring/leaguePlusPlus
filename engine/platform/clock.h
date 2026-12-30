// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/platform/clock.h
//
// A stopwatch, which tells the main loop how much time has passed.
//
// A game cannot assume that every picture takes the same time to draw. A slow
// computer may manage 30 a second, and a fast one 144. By measuring the time,
// we can make the game run at the same speed on both.

#ifndef LEAGUE_ENGINE_PLATFORM_CLOCK_H_
#define LEAGUE_ENGINE_PLATFORM_CLOCK_H_

// The part of the C++ library that deals with time. Its names are long, but it
// stops you mixing up seconds and milliseconds.
#include <chrono>

namespace league {

// Measures how much time has passed. Create one, and call Restart() once per
// picture:
//
//     Clock clock;
//     float seconds = clock.Restart();
//
// This class is so short that its code is written here in the header, and it
// needs no .cc file.
class Clock {
 public:
  // Returns the seconds since the last call (or since construction).
  //
  // Like pressing the button on a stopwatch that both reads and restarts it.
  float Restart() {
    // "auto" asks the compiler to work out the type. The real name of this
    // one is std::chrono::steady_clock::time_point, and it adds nothing for
    // a reader.
    //
    // A steady clock only ever moves forwards. The ordinary clock on your
    // computer can jump, for example when daylight saving time begins.
    const auto now = std::chrono::steady_clock::now();

    // Subtracting two moments gives a length of time. As a duration<float>,
    // it is measured in seconds, with a fraction.
    const std::chrono::duration<float> elapsed = now - last_;
    last_ = now;
    return elapsed.count();
  }

 private:
  // The moment of the last restart. It starts as the time the Clock was made.
  std::chrono::steady_clock::time_point last_ =
      std::chrono::steady_clock::now();
};

}  // namespace league

#endif  // LEAGUE_ENGINE_PLATFORM_CLOCK_H_
