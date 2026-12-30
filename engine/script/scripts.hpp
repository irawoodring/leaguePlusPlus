// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/script/scripts.hpp
//
// Lets games be written in Lua.
//
// WHY A SECOND LANGUAGE?
// C++ is fast, but it has to be compiled, and a mistake can crash everything.
// Lua is a small and friendly language, made to live inside other programs. You
// can change a Lua script while the game is running, and see the result at
// once. Many famous games are built this way: a fast engine in C++, and the
// rules of the game in a script.
//
// We say that Lua is EMBEDDED in our engine.

#ifndef LEAGUE_ENGINE_SCRIPT_SCRIPTS_HPP_
#define LEAGUE_ENGINE_SCRIPT_SCRIPTS_HPP_
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "services/services.hpp"
#include "systems/physics.hpp"
#include "world/world.hpp"

namespace eng {

// One piece of text that a script has put on the screen with hud.text().
//
// Scripts do not deal with pixels. So the place is a part of the screen: 0 is
// the left or the top, 1 is the right or the bottom, and 0.5 is the middle.
struct HudText {
    std::string text;
    Vec2 place{0.5f, 0.5f};
    float size = 4;  // how much the tiny font is enlarged
    Color color;
};

// Everything the script layer remembers. It is defined in script_state.hpp.
//
// Compiling anything that touches Lua is slow. So this header only mentions the
// name, and the details stay in the .cpp files that need them. This trick is
// called PIMPL, for "pointer to implementation".
struct ScriptState;

// Runs a game written in Lua. There is one of these for each scene that uses
// Lua. The game folder contains:
//
// - scripts/NAME.lua: behaviour for entities
// - prefabs.lua:      descriptions of the entities that can be spawned
// - levels/NAME.lua:  maps
//
// Mistakes in Lua never crash the engine. The error is logged and kept in
// error(), and that entity's script stops until its file is saved again. A
// level with a mistake in it is not loaded at all, so the old level carries on.
class Scripts {
public:
    // Starts Lua, and offers these parts of the scene to the scripts. All of
    // them must outlive this object. "folder" is where the game's Lua files
    // are.
    Scripts(Services services, World& world, Physics& physics, Color& background,
            std::filesystem::path folder);

    // Shuts Lua down. The body is in the .cpp file, where ScriptState is known.
    ~Scripts();

    // Replaces the world with the level in levels/NAME.lua. Returns false if it
    // has a mistake in it.
    bool loadLevel(const std::string& name);

    // Loads the current level again. The level and the prefabs are read from
    // disk, so any changes appear.
    void restartLevel();

    // Creates an entity from its description in prefabs.lua. Returns its id, or
    // 0 if there is a mistake. A PREFAB, short for "prefabricated", is a recipe
    // for an entity.
    EntityId spawn(const std::string& prefab, Vec2 position);

    // Calls update() in every script.
    void update(float dt);

    // Calls on_contact() in the scripts of both entities.
    void onContact(const Contact& contact);

    // Loads every script that has been saved since we last looked. This is HOT
    // RELOADING. update() does this by itself, twice a second.
    void reloadChangedFiles();

    // Returns the latest mistake in a script, or empty text if all is well.
    const std::string& error() const;

    // Returns the lines of text that scripts have set with hud.set().
    const std::map<std::string, std::string>& hud() const;

    // Returns the text that scripts have placed with hud.text().
    const std::map<std::string, HudText>& texts() const;

    // Returns the values that this entity's script remembers, one on each line,
    // or nothing if it has no script. Values that belong to the script's own
    // table are marked "(shared)", because all of its entities use the same
    // ones.
    std::vector<std::string> describe(EntityId id) const;

private:
    // The hidden details. unique_ptr deletes them for us.
    std::unique_ptr<ScriptState> state;
};

}  // namespace eng

#endif  // LEAGUE_ENGINE_SCRIPT_SCRIPTS_HPP_
