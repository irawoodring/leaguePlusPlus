// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/script/script_state.hpp
//
// Everything that the script layer has to remember.
//
// A FEW WORDS ABOUT LUA
// Lua has one way to group things together, the TABLE. It can be used as a
// list, or to look things up by name, or as an object with functions in it:
//
//     local player = { speed = 7, name = "Ada" }
//     print(player.speed)      -- 7
//
// "sol" is a library that lets C++ and Lua talk to each other. In our code, a
// sol::table is a Lua table, and a sol::object is any Lua value at all.

#ifndef LEAGUE_ENGINE_SCRIPT_SCRIPT_STATE_HPP_
#define LEAGUE_ENGINE_SCRIPT_SCRIPT_STATE_HPP_
// Private to the script folder. sol2 is slow to compile, so only the .cpp files
// here include it.
#include <sol/sol.hpp>

#include <filesystem>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

// Our own headers, for the parts of the engine that scripts can reach.
#include "script/scripts.hpp"
#include "services/services.hpp"
#include "systems/physics.hpp"
#include "world/world.hpp"

namespace eng {

// One Lua file, such as scripts/player.lua. Every player shares this table.
//
// "methods" is the table that the file returned, which holds its functions.
// "modified" is when the file was last saved, so we can notice a change.
struct ScriptClass {
    sol::table methods;
    std::filesystem::path file;
    std::filesystem::file_time_type modified;
    bool loaded = false;  // false until the file has loaded without a mistake
};

// The Lua object belonging to one entity: `self` in its script.
//
// If there are three slimes, there is one ScriptClass and there are three
// ScriptInstances. They share their functions, but each has its own values.
struct ScriptInstance {
    // The name of its script, so that we can find the ScriptClass.
    std::string className;

    // Its own table, which scripts know as "self".
    sol::table self;
    bool started = false;  // has start() finished?
    bool broken = false;   // stopped after an error, until the file changes
};

// All the data that the script layer shares between its .cpp files.
struct ScriptState {
    // A complete Lua, with all its variables. It is first in the list, so it is
    // destroyed last. Every sol::table below refers to it.
    sol::state lua;

    // The parts of the engine that scripts may use. World, Physics and the
    // background are references, because they belong to the Scene.
    Services services;
    World& world;
    Physics& physics;
    Color& background;

    // Where the game's Lua files are.
    std::filesystem::path folder;

    // What we have loaded, and which objects exist.
    std::map<std::string, ScriptClass> classes;
    std::map<EntityId, ScriptInstance> instances;

    // HUD stands for "heads-up display": the text on top of the game.
    // "hud" is the list at the top left, and "texts" are in places of their
    // own.
    std::map<std::string, std::string> hud;
    std::map<std::string, HudText> texts;
    std::map<std::string, std::string> errors;  // the latest from each script
    std::string levelName;                      // what restartLevel() loads
    std::optional<std::string> nextLevel;       // set by game.load_level()

    // Seconds since we last looked for changed files.
    float sinceReloadCheck = 0;
};

// Reads one value from a Lua table, or returns `fallback` if it is not there. A
// value of the wrong type is a mistake, so that throws, with a clear message.
//
// TEMPLATES
// A template is a pattern for making functions. T stands for a type that is
// chosen by whoever calls it. readField<float>(...) makes a version that
// returns a float, and readField<bool>(...) one that returns a bool. We write
// it only once, and the compiler makes the versions we need.
template <typename T, typename Key>
T readField(const sol::table& table, const Key& key, T fallback) {
    // Lua gives us "nil" for something that is not there. It means "nothing",
    // like nullptr in C++.
    const sol::object value = table[key];

    // "||" means "or". Either way, there is nothing here to read.
    if (!value.valid() || value.get_type() == sol::type::lua_nil) return fallback;

    // is<T>() asks "could this be a T?", and as<T>() turns it into one.
    if (value.is<T>()) return value.as<T>();

    // An ostringstream collects text with "<<", as std::cout does, but keeps it
    // in memory. It works for keys that are text, and for keys that are
    // numbers.
    std::ostringstream message;
    message << "the value of '" << key << "' has the wrong type";

    // str() gives us the text that has been collected.
    throw std::runtime_error(message.str());
}

// Reads one value from a Lua table, like readField(), but throws if it is not
// there.
template <typename T, typename Key>
T requireField(const sol::table& table, const Key& key) {
    // If it is there, let readField() check its type.
    const sol::object value = table[key];
    if (value.valid() && value.get_type() != sol::type::lua_nil)
        return readField<T>(table, key, T{});
    std::ostringstream message;
    message << "'" << key << "' is missing";
    throw std::runtime_error(message.str());
}

// The functions below are shared between the .cpp files in this folder.
//
// Gives Lua the world, physics, input, audio and other tables. It is defined in
// bindings.cpp.
void bindEngine(ScriptState& state);

// Turns a Lua description into an entity, without spawning it. `repeatX` is how
// many tiles wide it should be. Throws std::runtime_error if there is a mistake
// in the description. It is defined in prefab.cpp, as is spawnPrefab().
Entity makePrefab(ScriptState& state, const sol::table& prefabs, const std::string& name,
                  Vec2 position, int repeatX = 1);

// Reads a colour, such as { 255, 0, 0 }. A number that is left out counts as
// 255. It is defined in prefab.cpp too.
Color readColor(const sol::table& t);

// Makes a prefab and adds it to the world. Returns the new entity's id.
EntityId spawnPrefab(ScriptState& state, const std::string& name, Vec2 position);

// Reads a Lua file that returns a table, and returns that table. Throws
// std::runtime_error if the file has a mistake in it. It is defined in
// scripts.cpp.
sol::table loadTable(ScriptState& state, const std::filesystem::path& file);

}  // namespace eng

#endif  // LEAGUE_ENGINE_SCRIPT_SCRIPT_STATE_HPP_
