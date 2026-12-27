// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/starter_lua/main.cpp
//
// Starts an almost empty game that is written in Lua.
//
// You will hardly ever need to change this file. The game itself is in the Lua
// files beside it. Begin with scripts/player.lua, which also explains how to
// turn a copy of this folder into a game of your own.

#include <memory>
#include <string>

#include "core/engine.hpp"
#include "script/script_scene.hpp"

// The names that we use from the engine. See pong.cpp for an explanation.
using eng::Config;
using eng::Scene;
using eng::ScriptScene;
using eng::runGame;

// Returns the first scene, which runs the scripts in this folder.
static std::unique_ptr<Scene> makeFirstScene() {
    return std::make_unique<ScriptScene>(GAME_FOLDER, "level1");
}

int main(int argc, char** argv) {
    Config config;
    config.title = "My game";

    // Put your pictures and sounds in a folder called "assets", beside this
    // file. GAME_FOLDER comes from CMakeLists.txt.
    config.assetFolder = std::string(GAME_FOLDER) + "/assets";
    return runGame(config, makeFirstScene, argc, argv);
}
