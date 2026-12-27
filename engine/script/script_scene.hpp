// script_scene.hpp: a Scene that hands everything over to Lua.
//
// Compare this with PlayScene in samples/pong/pong.cpp. That
// scene contains the rules of a game. This one contains none,
// and asks the scripts instead.

#pragma once
#include <filesystem>
#include <memory>
#include <string>

#include "core/scene.hpp"
#include "script/scripts.hpp"

namespace eng {

// ": public Scene" means "a ScriptScene is a kind of Scene".
//
// A scene whose whole game is written in Lua.
class ScriptScene : public Scene {
public:
    // The folder that holds the Lua files, and the
    // name of the first level.
    ScriptScene(std::filesystem::path folder, std::string firstLevel);

    // "override" says that we are replacing a virtual function of
    // Scene. If we misspell its name, the compiler tells us that
    // there is nothing to replace.
    void start(Services& services) override;

    // These four are called by the engine, at the moments that
    // are described in scene.hpp.
    void update(Services& services, float dt) override;
    void onContact(Services& services, const Contact& contact) override;
    void drawOverlay(Renderer& renderer) override;

    // For the tests.
    Scripts& getScripts() { return *scripts; }

private:
    // Remembered from the constructor until start() needs them.
    //
    // The scripts cannot be created until start(), when we are given the
    // Services. So this is a pointer, which is empty at first.
    std::filesystem::path folder;
    std::string firstLevel;
    std::unique_ptr<Scripts> scripts;
};

}  // namespace eng
