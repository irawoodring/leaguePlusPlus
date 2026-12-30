// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/pong/main.cc
//
// Where the Pong program starts.
//
// Every C++ program begins in a function called main(). Ours is very short,
// because the engine does the work. It chooses some settings, and tells the
// engine which scene to begin with.

#include <string>

#include "engine/core/engine.h"
#include "samples/pong/pong.h"

// argc and argv are the words that were typed after the program's name.
int main(int argc, char** argv) {
  league::Config config;
  config.title = "Pong";

  // GAME_FOLDER is the path of this folder. CMakeLists.txt fills it in.
  config.asset_folder = std::string(GAME_FOLDER) + "/assets";

  // MakePong has no brackets after it. We are not calling it, but handing the
  // function itself to the engine, which calls it when it is ready.
  return league::RunGame(config, pong::MakePong, argc, argv);
}
