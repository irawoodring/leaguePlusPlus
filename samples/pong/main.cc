// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/pong/main.cc
//
// Where the Pong program starts.
//
// Every C++ program begins in a function called main(). Ours is very short,
// because the engine does the work. It chooses some settings, and tells the
// engine which scene to begin with.

#include "core/engine.h"
#include "pong.h"

// argc and argv are the words that were typed after the program's name.
int main(int argc, char** argv) {
    league::Config config;
    config.title = "Pong";

    // GAME_FOLDER is the path of this folder. CMakeLists.txt fills it in.
    config.assetFolder = std::string(GAME_FOLDER) + "/assets";

    // makePong has no brackets after it. We are not calling it, but handing the
    // function itself to the engine, which calls it when it is ready.
    return league::runGame(config, pong::makePong, argc, argv);
}
