// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/script/scripts.cc
//
// Loads the scripts, runs them, and copes with their mistakes.
//
// WHAT CAN GO WRONG
// People make mistakes in scripts all the time, and that must never bring down
// the whole engine. There are three kinds:
// - the file is not valid Lua, for example because of a missing "end"
// - the script does something impossible, such as adding 1 to nothing
// - the script never stops, because of an endless loop
//
// Every call into Lua from this file is protected against all three.

#include "engine/script/scripts.h"

// Then the headers of a library in C, those of C++ itself, and our own.
#include <SDL3/SDL.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "engine/core/scene.h"
#include "engine/math/vec2.h"
#include "engine/platform/log.h"
#include "engine/script/script_state.h"
#include "engine/services/services.h"
#include "engine/systems/physics.h"
#include "engine/world/entity.h"

namespace league {

// Returns when a file was last saved, or 0 if there is no such file. The number
// is only useful for comparing it with another one.
static int64_t WhenSaved(const std::string& file) {
  SDL_PathInfo info;
  return SDL_GetPathInfo(file.c_str(), &info) ? info.modify_time : 0;
}

// Stops a script that has been busy for far too long, by raising a Lua error.
// That ends the script, and not the engine.
//
// Lua can call one of our functions regularly while it runs, which is known as
// a HOOK. It calls this one after a huge number of instructions in a single
// call. The second parameter has no name, because we do not use it.
static void StopRunawayScript(lua_State* l, lua_Debug*) {
  luaL_error(l, "script ran for too long (is there an endless loop?)");
}

// Starts a fresh instruction count. Call it before running any Lua.
static void LimitInstructions(ScriptState& s) {
  // The ' marks only make the number easier to read. Twenty million small
  // steps take Lua a fraction of a second. No sensible script comes close to
  // that.
  constexpr int kLimit = 20'000'000;
  lua_sethook(s.lua, StopRunawayScript, LUA_MASKCOUNT, kLimit);
}

// Remembers a mistake, so that the game can show it, and logs it as well.
//
// `source` is the script's name, or "level". Each source keeps its latest
// error, so fixing one script does not hide a mistake in another.
static void Report(ScriptState& s, const std::string& source,
                   const std::string& message) {
  // A new message replaces the older one from the same script.
  s.errors[source] = message;
  LogError("Lua: " + message);
}

// Runs a whole Lua file. All of our Lua files end with "return" and a table,
// and that table is the result.
sol::table LoadTable(ScriptState& s, const std::string& file) {
  // Loading a file runs it, so it could contain an endless loop as well.
  LimitInstructions(s);
  // "Safe" and "protected" calls return errors instead of ending the program.
  const sol::protected_function_result result =
      s.lua.safe_script_file(file, sol::script_pass_on_error);

  // Turn a Lua error into a C++ exception. The functions that call this one
  // catch it, and report it.
  if (!result.valid()) {
    throw std::runtime_error(result.get<sol::error>().what());
  }

  // A common mistake is to forget the "return" on the last line of a script.
  if (result.get_type() != sol::type::table) {
    throw std::runtime_error(file + " must return a table");
  }
  return result.get<sol::table>();
}

// Loads the file into the class. On a mistake, whatever was there before stays.
static void LoadClass(ScriptState& s, const std::string& name,
                      ScriptClass& script) {
  try {
    // If this throws, we go straight to "catch", and the lines below never
    // run. So a bad file cannot damage the version that already works.
    const sol::table fresh = LoadTable(s, script.file);

    // Empty the old table, and then copy everything over from the new one.
    //
    // Refill the existing table. Every instance already points to it, so
    // they all change at once and keep their own values, such as health.
    script.methods.clear();
    for (const auto& [key, value] : fresh) {
      script.methods[key] = value;
    }

    // It worked, so any earlier mistake in this file has been put right.
    script.loaded = true;
    s.errors.erase(name);
  } catch (const std::exception& e) {
    Report(s, name, e.what());
  }
}

// Finds a script by name, and loads it the first time it is needed.
static ScriptClass& FindClass(ScriptState& s, const std::string& name) {
  // Do we have it already? Then there is nothing more to do.
  const auto found = s.classes.find(name);
  if (found != s.classes.end()) {
    return found->second;
  }

  // Square brackets create the entry. We keep it even if loading fails, so
  // that ReloadChangedFiles() will try again once the file has been
  // corrected.
  ScriptClass& script = s.classes[name];

  // Start with an empty table, which LoadClass() then fills.
  script.methods = s.lua.create_table();
  script.file = s.folder + "/scripts/" + name + ".lua";
  script.modified = WhenSaved(script.file);
  LoadClass(s, name, script);
  return script;
}

// Calls self:method(args...) if the script defines that method.
//
// The three dots mean "any number of parameters, of any types". So this one
// function can call update(dt) and also on_contact(other, nx, ny).
template <typename... Args>
static void Call(ScriptState& s, ScriptInstance& instance, const char* method,
                 Args... args) {
  // A broken script stays quiet. Otherwise it would report the same mistake
  // 60 times every second.
  if (instance.broken) {
    return;
  }

  // Scripts only write the functions that they need. If this one is missing,
  // there is nothing to call, and that is fine.
  const sol::object function = instance.self[method];
  if (!function.is<sol::function>()) {
    return;
  }

  // Every call gets a fresh allowance.
  LimitInstructions(s);

  // In Lua, "thing:update(dt)" is short for "thing.update(thing, dt)". That
  // is why we pass instance.self as the first argument.
  const sol::protected_function_result result =
      function.as<sol::protected_function>()(instance.self, args...);

  // The call failed. Stop this one entity's script. All the others carry on.
  if (!result.valid()) {
    instance.broken = true;
    Report(s, instance.class_name, result.get<sol::error>().what());
  }
}

// Makes `self` for every scripted entity that does not have one yet, forgets
// the ones whose entity has gone, and calls start() on any that need it.
static void UpdateInstances(ScriptState& s) {
  std::erase_if(s.instances,
                [&](const auto& item) { return !s.world.Find(item.first); });

  // Step 2: make a "self" for each new entity.
  for (const Entity& e : s.world.entities()) {
    // Skip the dead, those without a script, and those we have already met.
    if (!e.alive || !e.script || s.instances.contains(e.id)) {
      continue;
    }

    // Note which script it uses.
    ScriptInstance instance;
    instance.class_name = e.script->name;

    // self begins as a table that holds only the id. The script can add
    // whatever else it wants, such as self.health = 3.
    instance.self = s.lua.create_table_with("id", e.id);

    // A METATABLE changes how a table behaves. "__index" says where to look
    // for anything that is missing. If self has no "update", Lua looks for
    // it in the script's own table. This is how objects are usually made in
    // Lua.
    //
    // self.speed looks in self first, and then in the script's table.
    const sol::table methods = FindClass(s, e.script->name).methods;
    instance.self[sol::metatable_key] =
        s.lua.create_table_with("__index", methods);

    // Store it under the entity's id, so that we can find it again quickly.
    //
    // "instance" was only needed to prepare the values. std::move lets the
    // map take them over, instead of copying them. The loop makes a new,
    // fresh "instance" for the next entity.
    s.instances.emplace(e.id, std::move(instance));
  }

  // Step 3: call start() on those that have not started yet.
  //
  // Every instance exists before any start() runs, so they can find each
  // other.
  for (auto& [id, instance] : s.instances) {
    if (instance.started || instance.broken ||
        !s.classes.at(instance.class_name).loaded) {
      continue;
    }
    if (!s.world.Find(id)) {
      continue;  // destroyed by an earlier start()
    }

    // If start() worked, remember that, so it is never called twice. If it
    // failed, it is tried again once the file has been corrected.
    Call(s, instance, "start");
    instance.started = !instance.broken;
  }
}

// This fills in the members of ScriptState by name, in order. The dots are not
// a mistake: ".scene = scene" means "set the member called scene".
//
// std::move(folder) hands over the text of the path, to save a copy.
Scripts::Scripts(Services services, Scene& scene, std::string folder)
    : state_(new ScriptState{.lua = {},
                             .services = services,
                             .scene = scene,
                             .world = scene.world(),
                             .folder = std::move(folder),
                             .classes = {},
                             .instances = {},
                             .hud = {},
                             .texts = {},
                             .errors = {},
                             .level_name = {},
                             .next_level = {}}) {
  // Lua's own functions come in groups. We choose which ones to offer.
  //
  // No "io" or "os" library: a downloaded game cannot touch your files.
  state_->lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string,
                             sol::lib::table);
  for (const char* unsafe : {"dofile", "loadfile", "load"}) {
    state_->lua[unsafe] = sol::lua_nil;
  }

  // Now add our own functions, from bindings.cc.
  BindEngine(*state_);
}

// Written here, and not in the header, because this is where the compiler knows
// what a ScriptState is, and so how to delete it.
Scripts::~Scripts() = default;

// We promised to return a reference, so there must always be some text to refer
// to. A "static" variable inside a function is made once, and then kept. See
// AllTests() in tests/check.h for the reason why it uses "new".
const std::string& Scripts::error() const {
  static const std::string& none = *new std::string;
  return state_->errors.empty() ? none : state_->errors.begin()->second;
}

const std::map<std::string, std::string>& Scripts::hud() const {
  return state_->hud;
}
const std::map<std::string, HudText>& Scripts::texts() const {
  return state_->texts;
}

// Called from C++, so there is no Lua around to catch a mistake.
EntityId Scripts::Spawn(const std::string& prefab, Vec2 position) {
  try {
    // Try it. If anything goes wrong, "catch" reports it and returns 0.
    return SpawnPrefab(*state_, prefab, position);
  } catch (const std::exception& e) {
    Report(*state_, "level", e.what());
    return 0;
  }
}

// Turns the text map into entities. It does not add them to the world, because
// a mistake further down the map must not leave half a level behind.
static std::vector<Entity> ReadMap(ScriptState& s, sol::table level,
                                   const sol::table& prefabs) {
  // A level file has two parts. "rows" is the map, as lines of text, and
  // "legend" says what each symbol stands for.
  const sol::table rows = RequireField<sol::table>(level, "rows");
  const sol::table legend = RequireField<sol::table>(level, "legend");

  // size_t is the type that C++ uses for sizes. It is never negative.
  const size_t height = rows.size();
  if (height == 0) {
    throw std::runtime_error("the level has no rows");
  }

  // All rows must be as long as the first one.
  const size_t width = RequireField<std::string>(rows, 1).size();

  // Store the size in the Lua table too. The player's script uses it to stop
  // the camera at the edges of the level.
  level["width"] = width;
  level["height"] = height;

  // The entities that we have made so far.
  std::vector<Entity> entities;

  // Lua counts from 1, and C++ from 0. So the rows run from 1 to height, but
  // the letters within a line run from 0 to width - 1.
  //
  // Row 1 is the top of the map. The bottom-left tile is centred at (0.5,
  // 0.5).
  for (size_t row = 1; row <= height; ++row) {
    // Take one line of the map.
    const std::string line = RequireField<std::string>(rows, row);

    // "!=" means "is not equal to".
    if (line.size() != width) {
      throw std::runtime_error(
          "row " + std::to_string(row) + " has " + std::to_string(line.size()) +
          " characters, but row 1 has " + std::to_string(width));
    }

    // The map is written with the sky at the top, so row 1 is the highest
    // place.
    const float y = static_cast<float>(height - row) + 0.5f;

    // A "while" loop suits us better than a "for" here, because we
    // sometimes move on by more than one column at a time.
    size_t column = 0;
    while (column < width) {
      // Text that is made of one copy of this letter.
      const std::string symbol(1, line[column]);

      // A space is empty air, so move on to the next symbol.
      if (symbol == " ") {
        ++column;
        continue;
      }

      // Look it up in the legend. For example, "#" might stand for
      // "grass".
      const std::string prefab = ReadField<std::string>(legend, symbol, "");
      if (prefab.empty()) {
        throw std::runtime_error("the legend does not say what '" + symbol +
                                 "' is");
      }

      // Join neighbouring tiles into one long body. It is faster, and
      // things cannot catch on the joins.
      size_t run = 1;

      // Look at the recipe, to see whether it says "merge = true".
      const sol::table description =
          ReadField<sol::table>(prefabs, prefab, sol::lua_nil);
      if (description.valid() && ReadField<bool>(description, "merge", false)) {
        // Keep going to the right, as long as the symbol stays the
        // same.
        while (column + run < width && line[column + run] == line[column]) {
          ++run;
        }
      }

      // The middle of the run. A run of 1 at column 0 has its middle at
      // 0.5.
      const float x = static_cast<float>(column) + static_cast<float>(run) / 2;

      // Make it, and jump over all the tiles that we have just used.
      entities.push_back(
          MakePrefab(s, prefabs, prefab, {x, y}, static_cast<int>(run)));
      column += run;
    }
  }
  return entities;
}

bool Scripts::LoadLevel(const std::string& name) {
  ScriptState& s = *state_;
  s.level_name = name;  // even if it fails, so that R tries this level again
  try {
    // Do everything that could fail first...
    sol::table level = LoadTable(s, s.folder + "/levels/" + name + ".lua");
    const sol::table prefabs = LoadTable(s, s.folder + "/prefabs.lua");
    std::vector<Entity> entities = ReadMap(s, level, prefabs);

    // Scripts can read these as the global variables "level" and "prefabs".
    //
    // ...and only then replace the old level.
    level["name"] = name;
    s.lua["level"] = level;
    s.lua["prefabs"] = prefabs;

    // Out with the old level...
    s.world.Clear();

    // Forget the old scripts, the old text, and the old mistakes.
    s.instances.clear();
    s.hud.clear();
    s.texts.clear();
    std::erase_if(s.errors,
                  [](const auto& item) { return item.first == "level"; });

    // ...and in with the new. The world takes each entity out of our list.
    // An Entity cannot be copied, so std::move is required here. It leaves
    // a list of empty shells, which goes away at the end of this block.
    //
    // The "&" matters too. Without it, the loop would try to copy each
    // entity.
    for (Entity& e : entities) {
      s.world.Spawn(std::move(e));
    }

    // Put the new entities into the world straight away.
    s.world.Flush();

    // Start the scripts now, so the camera is in place before the next
    // picture. Then make it cut to the new level instead of sliding there.
    UpdateInstances(s);
    s.world.camera().previous_center = s.world.camera().center;
    return true;
  } catch (const std::exception& e) {
    // The old level is still there, because we had not touched it yet.
    Report(s, "level", "level '" + name + "': " + e.what());
    return false;
  }
}

void Scripts::RestartLevel() { LoadLevel(state_->level_name); }

// Look for changed files about twice a second. Looking in every step would
// waste time, because reading from the disk is slow.
void Scripts::Update(float dt) {
  ScriptState& s = *state_;

  s.since_reload_check += dt;
  if (s.since_reload_check > 0.5f) {
    // Start counting again from zero.
    s.since_reload_check = 0;
    ReloadChangedFiles();
  }

  // Prepare any new scripts, and then call update() on all of them. We check
  // that each entity still exists, since an earlier script may have destroyed
  // it.
  UpdateInstances(s);
  for (auto& [id, instance] : s.instances) {
    if (instance.started && s.world.Find(id)) {
      Call(s, instance, "update", dt);
    }
  }

  // A script asked for another level. We do it now, after the loop, because
  // changing level throws away the very list that we were looping over.
  if (s.next_level) {
    // Take the name out, and empty the optional, before we load. The new
    // level's scripts might ask for yet another level, and we must not wipe
    // that out.
    const std::string name = *s.next_level;
    s.next_level.reset();
    LoadLevel(name);
  }
}

void Scripts::OnContact(const Contact& c) {
  // A lambda with a name. We need the same few lines twice, once for each
  // side, and nobody outside this function needs them.
  //
  // Tell both sides. Each gets a normal that points from the other to itself,
  // so ny > 0.5 always means "I am on top of it".
  const auto tell = [&](EntityId self, EntityId other, Vec2 normal) {
    // Many entities have no script, such as walls. For those there is
    // nobody to tell.
    const auto found = state_->instances.find(self);
    // An earlier contact in this same step may have destroyed either one.
    if (found == state_->instances.end() || !found->second.started) {
      return;
    }
    if (!state_->world.Find(self) || !state_->world.Find(other)) {
      return;
    }

    // In the script:  function Player:on_contact(other, nx, ny)
    Call(*state_, found->second, "on_contact", other, normal.x, normal.y);
  };

  // The normal points from a to b. So a gets it the other way round.
  tell(c.a, c.b, -c.normal);
  tell(c.b, c.a, c.normal);
}

// Returns a Lua value as short text, as you would write it in a script.
static std::string ValueText(const sol::object& value) {
  // Lua values carry their type with them, so we can ask for it.
  switch (value.get_type()) {
    case sol::type::boolean:
      return value.as<bool>() ? "true" : "false";
    case sol::type::number: {
      // Whole numbers look best without a point: 3, and not 3.000.
      const double n = value.as<double>();
      char text[64];
      std::snprintf(text, sizeof(text), n == std::floor(n) ? "%.0f" : "%.3f",
                    n);

      // A number can have 300 digits, and then snprintf cuts it off.
      return text;
    }
    case sol::type::string:
      return "\"" + value.as<std::string>() + "\"";

    // It could be huge, or even contain itself. So do not look inside.
    case sol::type::table:
      return "{ ... }";

    // There are a few more types, which are rare.
    default:
      return "?";
  }
}

// Returns "name = value" for everything in the table, in alphabetical order.
//
// Lua keeps its tables in no special order. If we showed them like that, the
// lines could change places. A std::map is always sorted by its keys.
static std::map<std::string, std::string> DescribeValues(
    const sol::table& table, const std::string& note) {
  std::map<std::string, std::string> values;
  for (const auto& [key, value] : table) {
    // Functions do not change, so they tell us nothing here. And the names
    // of values are nearly always text.
    if (!key.is<std::string>() || value.get_type() == sol::type::function) {
      continue;
    }

    const std::string name = key.as<std::string>();
    values[name] = name + " = " + ValueText(value) + note;
  }
  return values;
}

std::vector<std::string> Scripts::Describe(EntityId id) const {
  const auto found = state_->instances.find(id);
  if (found == state_->instances.end()) {
    return {};
  }
  const ScriptInstance& instance = found->second;

  // A script that has stopped is a common reason why nothing moves.
  std::vector<std::string> lines;
  lines.push_back("SCRIPT: " + instance.class_name +
                  (instance.broken ? " (stopped)" : ""));

  // First what is in "self", and then what is shared. That is the order in
  // which Lua looks as well. So if a name is in both, the one in "self" wins.
  const auto own = DescribeValues(instance.self, "");
  const auto shared = DescribeValues(
      state_->classes.at(instance.class_name).methods, " (shared)");

  // The id is already at the top of the inspector.
  for (const auto& [name, line] : own) {
    if (name != "id") {
      lines.push_back(line);
    }
  }
  for (const auto& [name, line] : shared) {
    if (!own.contains(name)) {
      lines.push_back(line);
    }
  }
  return lines;
}

// Every file remembers when it was last saved. If that is different from what
// we saw before, then somebody has saved it again.
void Scripts::ReloadChangedFiles() {
  ScriptState& s = *state_;
  for (auto& [name, script] : s.classes) {
    // Some editors delete the file briefly as they save. Then it is 0.
    const int64_t modified = WhenSaved(script.file);
    if (modified == 0 || modified == script.modified) {
      continue;
    }

    // Remember the new time, or we would load the same file again and
    // again.
    script.modified = modified;

    LoadClass(s, name, script);
    if (s.errors.contains(name)) {
      continue;  // the old version keeps running
    }

    // The script is good again, so let its entities have another try.
    for (auto& [id, instance] : s.instances) {
      if (instance.class_name == name) {
        instance.broken = false;
      }
    }
    LogInfo("Reloaded " + name + ".lua");
  }
}

}  // namespace league
