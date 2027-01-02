// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/game_loops/common.h
//
// Shared code for the six game loop samples. Each sample draws one bouncing
// ball, and only the loop changes from one sample to the next. That makes the
// loops easy to compare.
//
// These samples use SDL3 directly, without the engine, so that the loop is the
// only thing you need to read.

#ifndef LEAGUE_SAMPLES_GAME_LOOPS_COMMON_H_
#define LEAGUE_SAMPLES_GAME_LOOPS_COMMON_H_

#include <SDL3/SDL.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace game_loops {

constexpr int kWidth = 640;
constexpr int kHeight = 480;
constexpr int kRadius = 16;

// Position is in pixels. Velocity is in pixels per second.
struct Ball {
  double x;
  double y;
  double vx;
  double vy;
};

inline Ball MakeBall() { return Ball{100.0, 100.0, 220.0, 170.0}; }

// The UPDATE step. Move by velocity times dt, where dt is in seconds, then bounce
// off the walls. Pixels per second times seconds gives pixels.
inline void UpdateBall(Ball& b, double dt) {
  b.x += b.vx * dt;
  b.y += b.vy * dt;
  if (b.x - kRadius < 0) {
    b.x = kRadius;
    b.vx = -b.vx;
  }
  if (b.x + kRadius > kWidth) {
    b.x = kWidth - kRadius;
    b.vx = -b.vx;
  }
  if (b.y - kRadius < 0) {
    b.y = kRadius;
    b.vy = -b.vy;
  }
  if (b.y + kRadius > kHeight) {
    b.y = kHeight - kRadius;
    b.vy = -b.vy;
  }
}

// The RENDER step. It reads a position and draws it. It never changes the ball.
inline void DrawBall(SDL_Renderer* renderer, double x, double y) {
  SDL_SetRenderDrawColor(renderer, 20, 20, 30, 255);
  SDL_RenderClear(renderer);
  SDL_SetRenderDrawColor(renderer, 230, 60, 60, 255);
  for (int dy = -kRadius; dy <= kRadius; ++dy) {
    // A horizontal line across the circle at height dy.
    const double half = std::sqrt(static_cast<double>(kRadius * kRadius - dy * dy));
    SDL_RenderLine(renderer, static_cast<float>(x - half), static_cast<float>(y + dy),
                   static_cast<float>(x + half), static_cast<float>(y + dy));
  }
  SDL_RenderPresent(renderer);
}

// The time in seconds from a steady clock. It only moves forward, so the
// difference between two readings is always a safe dt.
inline double NowSeconds() {
  using Clock = std::chrono::steady_clock;
  return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();
}

struct App {
  SDL_Window* window;
  SDL_Renderer* renderer;
};

// Opens a window and a renderer, with vsync on. Exits with a message if either fails.
inline App OpenApp(const char* title) {
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
    std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
    std::exit(1);
  }
  SDL_Window* window = SDL_CreateWindow(title, kWidth, kHeight, 0);
  SDL_Renderer* renderer = window ? SDL_CreateRenderer(window, nullptr) : nullptr;
  if (!renderer) {
    std::fprintf(stderr, "Window or renderer failed: %s\n", SDL_GetError());
    std::exit(1);
  }
  // Vsync makes each frame wait for the screen's refresh.
  SDL_SetRenderVSync(renderer, 1);
  return App{window, renderer};
}

inline void CloseApp(App& app) {
  SDL_DestroyRenderer(app.renderer);
  SDL_DestroyWindow(app.window);
  SDL_Quit();
}

// True when the player closes the window or presses Escape.
inline bool IsQuit(const SDL_Event& event) {
  if (event.type == SDL_EVENT_QUIT) return true;
  return event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE;
}

}  // namespace game_loops

#endif  // LEAGUE_SAMPLES_GAME_LOOPS_COMMON_H_
