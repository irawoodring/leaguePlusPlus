// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/pong/pong.hpp
//
// The only thing that the rest of the world needs to know about Pong.
//
// All the details are hidden in pong.cpp. main.cpp uses this function to start
// the game, and the tests use it to play the game without a window.

#pragma once
#include <memory>

#include "core/scene.hpp"

// Returns Pong's first scene: the title screen.
std::unique_ptr<eng::Scene> makePong();
