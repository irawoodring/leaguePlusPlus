// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/game_loops/loop2_clamped.cc
//
// Loop type 2: clamped (semi-fixed) timestep.
//
// The same as loop 1, but dt is capped at kMaxDt. A long stall, such as dragging
// the window, then runs in slow motion instead of making the ball jump.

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

// The most time the world may move forward in one frame, in seconds.
constexpr double kMaxDt = 0.05;

int main() {
  App app = OpenApp("Loop 2: clamped variable timestep");
  Ball ball = MakeBall();
  double last = NowSeconds();
  bool running = true;

  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (IsQuit(event)) running = false;
    }

    const double now = NowSeconds();
    const double dt = std::min(now - last, kMaxDt);  // the clamp
    last = now;

    UpdateBall(ball, dt);
    DrawBall(app.renderer, ball.x, ball.y);
  }

  CloseApp(app);
  return 0;
}
