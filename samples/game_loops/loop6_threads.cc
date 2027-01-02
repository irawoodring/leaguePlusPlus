// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/game_loops/loop6_threads.cc
//
// Loop type 6: update and render on separate threads.
//
// A second thread runs the updates at a fixed step and saves a snapshot after
// each one. The main thread draws the latest snapshot as fast as the screen
// allows. The mutex stops the two threads from reading and writing the snapshot
// at the same time.

#include <atomic>
#include <mutex>
#include <thread>

#include "common.h"

using game_loops::App;
using game_loops::Ball;
using game_loops::DrawBall;
using game_loops::CloseApp;
using game_loops::IsQuit;
using game_loops::MakeBall;
using game_loops::OpenApp;
using game_loops::UpdateBall;

constexpr double kStep = 1.0 / 60.0;

int main() {
  App app = OpenApp("Loop 6: update and render threads");
  std::mutex snapshot_mutex;
  Ball snapshot = MakeBall();
  std::atomic<bool> running{true};

  // The UPDATE thread. It keeps its own clock, so the step stays fixed.
  std::thread updater([&] {
    using Clock = std::chrono::steady_clock;
    const auto step = std::chrono::duration_cast<Clock::duration>(
        std::chrono::duration<double>(kStep));
    Ball ball = MakeBall();
    auto next = Clock::now();
    while (running) {
      UpdateBall(ball, kStep);
      {
        std::lock_guard<std::mutex> lock(snapshot_mutex);
        snapshot = ball;  // publish the newest state
      }
      next += step;
      std::this_thread::sleep_until(next);
    }
  });

  // The RENDER loop, on the main thread. It draws whatever state is newest.
  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (IsQuit(event)) running = false;
    }

    Ball current;
    {
      std::lock_guard<std::mutex> lock(snapshot_mutex);
      current = snapshot;
    }
    DrawBall(app.renderer, current.x, current.y);
  }

  updater.join();
  CloseApp(app);
  return 0;
}
