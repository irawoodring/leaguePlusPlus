// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/pong/pong.h
//
// The only thing that the rest of the world needs to know about Pong.
//
// All the details are hidden in pong.cc. main.cc uses this function to start
// the game, and the tests use it to play the game without a window.

#ifndef LEAGUE_SAMPLES_PONG_PONG_H_
#define LEAGUE_SAMPLES_PONG_PONG_H_
#include <memory>

#include "engine/core/scene.h"

namespace pong {

// Returns Pong's first scene: the title screen.
std::unique_ptr<league::Scene> MakePong();

}  // namespace pong

#endif  // LEAGUE_SAMPLES_PONG_PONG_H_
