// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/game_loops/loop5_event_driven.cc
//
// Loop type 5: event-driven loop.
//
// The main thread sleeps in SDL_WaitEvent until an event arrives. A timer sends
// a "tick" event about 60 times a second, so the loop only works when there is
// something to do. Between ticks it uses no CPU.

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

constexpr Uint32 kTickMs = 16;  // about 60 ticks per second

// Runs on the timer's own thread. It sends a tick event to the main loop.
// Returning the interval keeps the timer repeating.
Uint32 SDLCALL SendTick(void* /*userdata*/, SDL_TimerID /*timer*/, Uint32 interval) {
  SDL_Event event{};
  event.type = SDL_EVENT_USER;
  SDL_PushEvent(&event);
  return interval;
}

int main() {
  App app = OpenApp("Loop 5: event-driven");
  Ball ball = MakeBall();
  double last = NowSeconds();
  SDL_AddTimer(kTickMs, SendTick, nullptr);

  bool running = true;
  while (running) {
    SDL_Event event;
    SDL_WaitEvent(&event);  // sleeps until something happens
    if (IsQuit(event)) {
      running = false;
    } else if (event.type == SDL_EVENT_USER) {
      const double now = NowSeconds();
      UpdateBall(ball, now - last);
      last = now;
      DrawBall(app.renderer, ball.x, ball.y);
    }
  }

  CloseApp(app);
  return 0;
}
