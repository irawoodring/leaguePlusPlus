// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: assignments/tests/temporary_game.hpp
//
// A Lua game in a temporary folder, for the tests of the assignments.
//
// The tests need levels and scripts of their own. They must not put them into
// your game, so they work with a copy, which is deleted afterwards.

#ifndef LEAGUE_ASSIGNMENTS_TESTS_TEMPORARY_GAME_HPP_
#define LEAGUE_ASSIGNMENTS_TESTS_TEMPORARY_GAME_HPP_
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include "core/engine.hpp"
#include "script/script_scene.hpp"

// Makes a folder for a game, and runs the game that you put into it. Example:
//
//     TemporaryGame game;
//     game.write("prefabs.lua", "return {}");
//     game.start("one");
class TemporaryGame {
public:
    // Makes an empty game.
    TemporaryGame() {
        // Use the time to make up a name that nobody else is using.
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        folder = std::filesystem::temp_directory_path() / ("assignment_" + std::to_string(stamp));
        std::filesystem::create_directories(folder / "scripts");
        std::filesystem::create_directories(folder / "levels");
    }

    // Makes a copy of a whole game.
    explicit TemporaryGame(const std::filesystem::path& original) : TemporaryGame() {
        std::filesystem::copy(original, folder,
                              std::filesystem::copy_options::recursive |
                                  std::filesystem::copy_options::overwrite_existing);
    }

    // Closes the engine first, and then deletes the files that it was using.
    ~TemporaryGame() {
        engine.reset();
        std::filesystem::remove_all(folder);
    }

    // There must only be one owner of the folder. See window.hpp.
    TemporaryGame(const TemporaryGame&) = delete;
    TemporaryGame& operator=(const TemporaryGame&) = delete;

    // Writes one file of the game.
    void write(const std::string& file, const std::string& text) const {
        std::ofstream(folder / file) << text;
    }

    // Starts the engine, without a window, at this level.
    void start(const std::string& level) {
        eng::Config config;
        config.headless = true;
        config.assetFolder = folder / "assets";
        engine = std::make_unique<eng::Engine>(config);
        engine->start(std::make_unique<eng::ScriptScene>(folder, level));
    }

    // Moves the game forward.
    void step(int count = 1) const {
        for (int i = 0; i < count; ++i) engine->step();
    }

    // Return the parts that a test wants to look at.
    eng::ScriptScene& scene() const { return static_cast<eng::ScriptScene&>(engine->currentScene()); }
    eng::Input& input() const { return engine->getInput(); }
    const std::string& error() const { return scene().getScripts().error(); }

    // Returns one line of the text on the screen, or empty text if it is not
    // there.
    std::string hud(const std::string& slot) const {
        const auto& lines = scene().getScripts().hud();
        const auto found = lines.find(slot);
        return found == lines.end() ? "" : found->second;
    }

private:
    std::filesystem::path folder;
    std::unique_ptr<eng::Engine> engine;
};

#endif  // LEAGUE_ASSIGNMENTS_TESTS_TEMPORARY_GAME_HPP_
