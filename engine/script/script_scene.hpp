// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/script/script_scene.hpp
//
// A Scene that hands everything over to Lua.
//
// Compare this with PlayScene in samples/pong/pong.cpp. That scene contains the
// rules of a game. This one contains none, and asks the scripts instead.

#ifndef LEAGUE_ENGINE_SCRIPT_SCRIPT_SCENE_HPP_
#define LEAGUE_ENGINE_SCRIPT_SCRIPT_SCENE_HPP_
#include <filesystem>
#include <memory>
#include <string>

#include "core/scene.hpp"
#include "script/scripts.hpp"

namespace eng {

// A scene whose whole game is written in Lua.
//
// ": public Scene" means "a ScriptScene is a kind of Scene".
class ScriptScene : public Scene {
public:
    // Remembers the folder that holds the Lua files, and the name of the first
    // level. Nothing is loaded until start().
    ScriptScene(std::filesystem::path folder, std::string firstLevel);

    // Starts Lua, and loads the first level.
    //
    // "override" says that we are replacing a virtual function of Scene. If we
    // misspell its name, the compiler tells us that there is nothing to
    // replace.
    void start(Services& services) override;

    // These are called by the engine, at the moments that are described in
    // scene.hpp.
    void update(Services& services, float dt) override;
    void onContact(Services& services, const Contact& contact) override;
    void drawOverlay(Renderer& renderer) override;
    std::vector<std::string> describe(EntityId id) override;

    // Returns the scripts, for the tests. Only call this after start().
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

#endif  // LEAGUE_ENGINE_SCRIPT_SCRIPT_SCENE_HPP_
