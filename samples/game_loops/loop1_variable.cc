// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/game_loops/loop1_variable.cc
//
// Loop type 1: variable timestep.
//
// Each frame uses the real time that the previous frame took. It is the simplest
// loop to write. But the step size changes with the computer's speed, so two
// runs can end up in different places.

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

int main() {
  App app = OpenApp("Loop 1: variable timestep");
  Ball ball = MakeBall();
  double last = NowSeconds();
  bool running = true;

  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (IsQuit(event)) running = false;
    }

    const double now = NowSeconds();
    const double dt = now - last;  // real time since the last frame
    last = now;

    UpdateBall(ball, dt);
    DrawBall(app.renderer, ball.x, ball.y);
  }

  CloseApp(app);
  return 0;
}
