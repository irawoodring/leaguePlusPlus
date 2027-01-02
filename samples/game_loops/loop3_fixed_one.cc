// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/game_loops/loop3_fixed_one.cc
//
// Loop type 3: fixed timestep, one update per frame.
//
// Every update moves time forward by exactly kStep. The game is repeatable, but
// if a frame runs late, the whole game slows down with it.

#include "common.h"

using game_loops::App;
using game_loops::Ball;
using game_loops::DrawBall;
using game_loops::CloseApp;
using game_loops::IsQuit;
using game_loops::MakeBall;
using game_loops::OpenApp;
using game_loops::UpdateBall;

// One update is 1/60 of a second, always.
constexpr double kStep = 1.0 / 60.0;

int main() {
  App app = OpenApp("Loop 3: fixed, one update per frame");
  Ball ball = MakeBall();
  bool running = true;

  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (IsQuit(event)) running = false;
    }

    UpdateBall(ball, kStep);  // exactly one fixed step per frame
    DrawBall(app.renderer, ball.x, ball.y);
  }

  CloseApp(app);
  return 0;
}
