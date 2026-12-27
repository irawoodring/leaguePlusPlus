// main.cpp: where the platformer program starts.
//
// The platformer: the week 11 milestone. The whole game is in the Lua files
// beside this one. Change a script while the game runs, and save it, to see
// the change at once.

#include "core/engine.hpp"
#include "script/script_scene.hpp"

using namespace eng;

int main(int argc, char** argv) {
    Config config;
    config.title = "Platformer";

    // GAME_FOLDER is the path of this folder. CMakeLists.txt
    // fills it in, so that the game reads its files from here,
    // wherever the program itself is.
    config.assetFolder = std::string(GAME_FOLDER) + "/assets";

    // A lambda that makes the first scene. "->
    // std::unique_ptr<Scene>" says what it returns: some kind of
    // Scene. Without it, C++ would choose ScriptScene.
    return runGame(
        config,
        []() -> std::unique_ptr<Scene> {
            auto scene = std::make_unique<ScriptScene>(GAME_FOLDER, "level1");

            // A light blue sky.
            scene->background = {126, 190, 230, 255};
            return scene;
        },
        argc, argv);
}
