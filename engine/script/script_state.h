// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/script/script_state.h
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

#ifndef LEAGUE_ENGINE_SCRIPT_SCRIPT_STATE_H_
#define LEAGUE_ENGINE_SCRIPT_SCRIPT_STATE_H_

#include <cstdint>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

// The library that connects us to Lua. It is slow to compile, so only the files
// in this folder include it.
#include <sol/sol.hpp>

// Our own headers, for the parts of the engine that scripts can reach.
#include "engine/core/scene.h"
#include "engine/math/shapes.h"
#include "engine/math/vec2.h"
#include "engine/script/scripts.h"
#include "engine/services/services.h"
#include "engine/world/entity.h"
#include "engine/world/world.h"

namespace league {

// One Lua file, such as scripts/player.lua. Every player shares this table.
//
// "methods" is the table that the file returned, which holds its functions.
// "modified" is when the file was last saved, so we can notice a change.
struct ScriptClass {
  sol::table methods;
  std::string file;
  int64_t modified = 0;
  bool loaded = false;  // false until the file has loaded without a mistake
};

// The Lua object belonging to one entity: `self` in its script.
//
// If there are three slimes, there is one ScriptClass and there are three
// ScriptInstances. They share their functions, but each has its own values.
struct ScriptInstance {
  // The name of its script, so that we can find the ScriptClass.
  std::string class_name;

  // Its own table, which scripts know as "self".
  sol::table self;
  bool started = false;  // has start() finished?
  bool broken = false;   // stopped after an error, until the file changes
};

// All the data that the script layer shares between its .cc files.
struct ScriptState {
  // A complete Lua, with all its variables. It is first in the list, so it is
  // destroyed last. Every sol::table below refers to it.
  sol::state lua;

  // The parts of the engine that scripts may use. The Scene is a reference,
  // because it does not belong to us. The World is part of the Scene, but we
  // need it so often that it has a name of its own.
  Services services;
  Scene& scene;
  World& world;

  // Where the game's Lua files are.
  std::string folder;

  // What we have loaded, and which objects exist.
  std::map<std::string, ScriptClass> classes;
  std::map<EntityId, ScriptInstance> instances;

  // HUD stands for "heads-up display": the text on top of the game.
  // "hud" is the list at the top left, and "texts" are in places of their
  // own.
  std::map<std::string, std::string> hud;
  std::map<std::string, HudText> texts;
  std::map<std::string, std::string> errors;  // the latest from each script
  std::string level_name;                     // what RestartLevel() loads
  std::optional<std::string> next_level;      // set by game.load_level()

  // Seconds since we last looked for changed files.
  float since_reload_check = 0;
};

// Reads one value from a Lua table, or returns `fallback` if it is not there. A
// value of the wrong type is a mistake, so that throws, with a clear message.
//
// TEMPLATES
// A template is a pattern for making functions. T stands for a type that is
// chosen by whoever calls it. ReadField<float>(...) makes a version that
// returns a float, and ReadField<bool>(...) one that returns a bool. We write
// it only once, and the compiler makes the versions we need.
template <typename T, typename Key>
T ReadField(const sol::table& table, const Key& key, T fallback) {
  // Lua gives us "nil" for something that is not there. It means "nothing",
  // like nullptr in C++.
  const sol::object value = table[key];

  // "||" means "or". Either way, there is nothing here to read.
  if (!value.valid() || value.get_type() == sol::type::lua_nil) {
    return fallback;
  }

  // is<T>() asks "could this be a T?", and as<T>() turns it into one.
  if (value.is<T>()) {
    return value.as<T>();
  }

  // An ostringstream collects text with "<<", as std::cout does, but keeps it
  // in memory. It works for keys that are text, and for keys that are
  // numbers.
  std::ostringstream message;
  message << "the value of '" << key << "' has the wrong type";

  // str() gives us the text that has been collected.
  throw std::runtime_error(message.str());
}

// Reads one value from a Lua table, like ReadField(), but throws if it is not
// there.
template <typename T, typename Key>
T RequireField(const sol::table& table, const Key& key) {
  // If it is there, let ReadField() check its type.
  const sol::object value = table[key];
  if (value.valid() && value.get_type() != sol::type::lua_nil) {
    return ReadField<T>(table, key, T{});
  }
  std::ostringstream message;
  message << "'" << key << "' is missing";
  throw std::runtime_error(message.str());
}

// The functions below are shared between the .cc files in this folder.
//
// Gives Lua the world, physics, input, audio and other tables. It is defined in
// bindings.cc.
void BindEngine(ScriptState& state);

// Turns a Lua description into an entity, without spawning it. `repeat_x` is
// how many tiles wide it should be. Throws std::runtime_error if there is a
// mistake in the description. It is defined in prefab.cc, as is SpawnPrefab().
Entity MakePrefab(ScriptState& state, const sol::table& prefabs,
                  const std::string& name, Vec2 position, int repeat_x = 1);

// Reads a colour, such as { 255, 0, 0 }. A number that is left out counts as
// 255. It is defined in prefab.cc too.
Color ReadColor(const sol::table& t);

// Makes a prefab and adds it to the world. Returns the new entity's id.
EntityId SpawnPrefab(ScriptState& state, const std::string& name,
                     Vec2 position);

// Reads a Lua file that returns a table, and returns that table. Throws
// std::runtime_error if the file has a mistake in it. It is defined in
// scripts.cc.
sol::table LoadTable(ScriptState& state, const std::string& file);

}  // namespace league

#endif  // LEAGUE_ENGINE_SCRIPT_SCRIPT_STATE_H_
