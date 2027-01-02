// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/game_loops/loop4_accumulator.cc
//
// Loop type 4: fixed timestep with an accumulator and interpolation.
//
// Real time goes into a bank (the accumulator). Each whole kStep taken out of it
// runs one update. The leftover, alpha, blends the drawing between the last two
// states. The result is repeatable and smooth on any screen.

#include <algorithm>

#include "common.h"

using game_loops::App;
using game_loops::Ball;
using game_loops::DrawBall;
using game_loops::CloseApp;
using game_loops::IsQuit;
using game_loops::MakeBall;
using game_loops::NowSeconds;
using game_loops::OpenApp;
using game_loops::UpdateBall;

constexpr double kStep = 1.0 / 60.0;

// Caps the time added to the bank, so one huge stall cannot cause a spiral of death.
constexpr double kMaxFrame = 0.25;

int main() {
  App app = OpenApp("Loop 4: fixed timestep with accumulator");
  Ball ball = MakeBall();
  Ball previous = ball;  // the state before the most recent update
  double accumulator = 0.0;
  double last = NowSeconds();
  bool running = true;

  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (IsQuit(event)) running = false;
    }

    // Deposit this frame's real time into the bank.
    const double now = NowSeconds();
    accumulator += std::min(now - last, kMaxFrame);
    last = now;

    // Withdraw whole steps, and run one update for each.
    while (accumulator >= kStep) {
      previous = ball;
      UpdateBall(ball, kStep);
      accumulator -= kStep;
    }

    // alpha is the leftover, from 0 up to (not including) 1.
    const double alpha = accumulator / kStep;
    const double x = previous.x + (ball.x - previous.x) * alpha;
    const double y = previous.y + (ball.y - previous.y) * alpha;
    DrawBall(app.renderer, x, y);
  }

  CloseApp(app);
  return 0;
}
