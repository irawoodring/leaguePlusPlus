// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/script/bindings.cc
//
// The functions that Lua scripts can call.
//
// A BINDING connects a name in Lua to a function in C++. Take this line:
//
//     world["exists"] = [&s](EntityId id) { return ...; };
//
// After that, a script can write world.exists(5), and our C++ code runs. sol
// converts the values in both directions, and checks that they have the right
// types.
//
// To give scripts a new ability, add a line here. That is all there is to it!
//
// Everything Lua is allowed to do. Lua only ever sees entity ids, never
// pointers, because a script can keep an id long after the entity has gone.

#include <algorithm>
#include <stdexcept>
#include <tuple>

#include "platform/log.h"

// This brings in sol and Lua. The headers below are for the parts of the engine
// that we offer to scripts.
#include "script/script_state.h"
#include "services/assets.h"
#include "services/audio.h"
#include "services/input.h"
#include "systems/sprites.h"

namespace league {

// Finds an entity that has to exist. If it does not, the script made a mistake,
// and it gets an error instead of a crash.
//
// sol2 turns C++ exceptions into Lua errors, which name the line at fault.
static Entity& need(ScriptState& s, EntityId id) {
    // If we found it, return the entity itself. "*e" means "the thing that e
    // points to".
    if (Entity* e = s.world.find(id)) return *e;

    // std::to_string turns a number into text, so that it can be joined on with
    // +.
    throw std::runtime_error("there is no entity " + std::to_string(id) + " (was it destroyed?)");
}

// The same, but the entity must also have a sprite.
//
// Notice how a function can build on another one. need() has already dealt with
// entities that do not exist, so only the sprite is left to check.
static Sprite& needSprite(ScriptState& s, EntityId id) {
    // need() either gives us an entity or throws. So on the next line we can be
    // sure that we have one.
    Entity& e = need(s, id);
    if (!e.sprite) throw std::runtime_error("entity " + std::to_string(id) + " has no sprite");
    return *e.sprite;
}

// Gives Lua the "world" table, for finding, making and moving entities.
//
// "create_named_table" makes a Lua table, and a global variable to hold it.
//
// [&s] means that each lambda remembers a reference to s. That is safe, because
// s owns the Lua state, and so lives at least as long as they do.
static void bindWorld(ScriptState& s) {
    // WORLD: creating, finding and changing entities.
    sol::table world = s.lua.create_named_table("world");

    // In Lua:  local id = world.spawn("coin", 4, 2)
    //
    // {x, y} turns the two numbers into a Vec2.
    world["spawn"] = [&s](const std::string& prefab, float x, float y) {
        // An unknown prefab name throws an error, which sol passes on to the
        // script.
        return spawnPrefab(s, prefab, {x, y});
    };

    // Remember that destroyed entities stay until the end of the step.
    world["destroy"] = [&s](EntityId id) { s.world.destroy(id); };

    // In Lua:  if world.exists(self.target) then ... end
    //
    // It is worth asking before you use an id that you have kept for a while.
    world["exists"] = [&s](EntityId id) { return s.world.find(id) != nullptr; };

    // What kind of thing is it?
    world["tag"] = [&s](EntityId id) { return need(s, id).tag; };

    // A Lua function may return several values at once: local x, y = ... A C++
    // function cannot, so we return a TUPLE, which is a small bundle of values,
    // and sol unpacks it.
    world["position"] = [&s](EntityId id) {
        // make_tuple bundles the two numbers.
        const Vec2 p = need(s, id).transform.position;
        return std::make_tuple(p.x, p.y);
    };

    // "-> type" after the parameters says what a lambda returns. An empty
    // optional turns into nil in Lua.
    world["find"] = [&s](const std::string& tag) -> sol::optional<EntityId> {
        // Give Lua the id, and never the pointer.
        if (const Entity* e = s.world.findTag(tag)) return e->id;
        return sol::nullopt;
    };
    // Another entity's `self`, for calling its methods:
    // world.script(id):hurt(1)
    world["script"] = [&s](EntityId id) -> sol::object {
        // Every scripted entity has an instance, and that holds its "self"
        // table.
        const auto found = s.instances.find(id);
        if (found == s.instances.end()) return sol::lua_nil;
        return found->second.self;
    };

    // Report a wrong name, rather than silently showing nothing.
    world["animate"] = [&s](EntityId id, const std::string& name) {
        // In Lua:  world.animate(self.id, "run")
        Sprite& sprite = needSprite(s, id);

        // The names come from the "animations" part of the prefab. A spelling
        // mistake is likely here, so we check.
        if (!sprite.animations.contains(name))
            throw std::runtime_error("there is no animation named '" + name + "'");
        playAnimation(sprite, name);
    };

    // Mirrors the picture, so one drawing can face both left and right.
    world["flip"] = [&s](EntityId id, bool flip) { needSprite(s, id).flipX = flip; };

    // Colours it. 255, 255, 255 is the normal look.
    world["tint"] = [&s](EntityId id, int r, int g, int b) {
        // A script might pass 300 or -5, so squeeze it into the range 0 to 255.
        const auto channel = [](int v) { return static_cast<uint8_t>(std::clamp(v, 0, 255)); };
        needSprite(s, id).tint = {channel(r), channel(g), channel(b), 255};
    };

    // The colour behind everything. It stays until somebody changes it.
    //
    // In Lua:  world.background({ 20, 20, 40 })
    world["background"] = [&s](const sol::table& color) { s.scene.set_background(readColor(color)); };
}

// Gives Lua the "physics" table.
//
// These pass the request on to our Physics class, after finding the entity.
static void bindPhysics(ScriptState& s) {
    // PHYSICS: moving things, and feeling for what is around them.
    sol::table physics = s.lua.create_named_table("physics");
    physics["velocity"] = [&s](EntityId id) {
        // In Lua:  local vx, vy = physics.velocity(self.id)
        const Vec2 v = s.scene.physics().velocity(need(s, id));
        return std::make_tuple(v.x, v.y);
    };

    // In Lua:  physics.set_velocity(self.id, 3, 0)
    physics["set_velocity"] = [&s](EntityId id, float x, float y) {
        s.scene.physics().setVelocity(need(s, id), {x, y});
    };

    // Changes only the sideways speed. Walking must not stop you from falling!
    physics["set_velocity_x"] = [&s](EntityId id, float x) {
        Entity& e = need(s, id);

        // The new x, together with the y that it already had.
        s.scene.physics().setVelocity(e, {x, s.scene.physics().velocity(e).y});
    };

    // And this changes only the vertical speed, for jumping.
    physics["set_velocity_y"] = [&s](EntityId id, float y) {
        Entity& e = need(s, id);
        s.scene.physics().setVelocity(e, {s.scene.physics().velocity(e).x, y});
    };

    // In Lua:  physics.impulse(self.id, 0, 5)
    //
    // Unlike set_velocity, this ADDS to the speed that is already there.
    //
    // A sudden push.
    physics["impulse"] = [&s](EntityId id, float x, float y) { s.scene.physics().impulse(need(s, id), {x, y}); };

    // In Lua:  physics.teleport(self.id, self.start_x, self.start_y)
    physics["teleport"] = [&s](EntityId id, float x, float y) { s.scene.physics().teleport(need(s, id), {x, y}); };
    // The id of whatever this entity is standing on, or nil in the air.
    physics["ground"] = [&s](EntityId id) -> sol::optional<EntityId> {
        // In Lua:  if physics.ground(self.id) then ... end
        //
        // In Lua, nil counts as false, and any number counts as true.
        const auto ground = s.scene.physics().ground(need(s, id));
        // Skip something destroyed earlier in this step: its body still exists.
        if (ground && s.world.find(*ground)) return *ground;
        return sol::nullopt;
    };
    // Returns id, x, y, normal_x, normal_y, or nil if nothing was hit.
    physics["raycast"] = [&s](float x, float y, float dx, float dy) {
        // This is for functions that do not always return the same number of
        // values.
        sol::variadic_results results;

        // In Lua, to look 2 metres to the right:
        //
        //     local id = physics.raycast(x, y, 2, 0)
        const auto hit = s.scene.physics().raycast({x, y}, {dx, dy});
        if (hit && s.world.find(hit->entity)) {
            results.push_back({s.lua, sol::in_place, hit->entity});

            // We can loop over a list written right here, inside { }.
            for (const float value : {hit->point.x, hit->point.y, hit->normal.x, hit->normal.y})
                results.push_back({s.lua, sol::in_place, value});
        } else {
            // Nothing was hit, so we return nil and nothing else.
            results.push_back({s.lua, sol::in_place, sol::lua_nil});
        }
        return results;
    };
}

// Called once, before any script runs.
void bindEngine(ScriptState& s) {
    // The two large groups have functions of their own. The small ones are
    // here.
    bindWorld(s);
    bindPhysics(s);

    // INPUT: what is the player doing?
    sol::table input = s.lua.create_named_table("input");

    // Held down, just pressed, or a direction. See input.h.
    input["down"] = [&s](const std::string& action) { return s.services.input.down(action); };

    // In Lua:  if input.pressed("jump") then ... end
    input["pressed"] = [&s](const std::string& action) { return s.services.input.pressed(action); };
    input["axis"] = [&s](const std::string& name) { return s.services.input.axis(name); };

    // Chooses the keys for an action. The names are the same as in C++. See
    // Input::bind().
    //
    // In Lua:  input.bind("shoot", { "X", "Mouse Left" })
    input["bind"] = [&s](const std::string& action, const sol::object& keys) {
        // Forgetting the curly brackets is an easy mistake, so explain it.
        if (!keys.is<sol::table>())
            throw std::runtime_error("the keys must be a list, such as { \"X\" }");

        // Turn the Lua list into a C++ one. Lua counts from 1.
        const sol::table list = keys.as<sol::table>();
        std::vector<std::string> names;
        for (size_t i = 1; i <= list.size(); ++i) names.push_back(requireField<std::string>(list, i));
        if (!s.services.input.bind(action, names))
            throw std::runtime_error("there is no such key for the action '" + action + "'");
    };

    // Where the mouse is, in metres. Scripts never deal with pixels, so we ask
    // the camera to convert it here.
    //
    // In Lua:  local x, y = input.mouse()
    input["mouse"] = [&s] {
        const Vec2 p = s.world.camera().toWorld(s.services.input.mouse());
        return std::make_tuple(p.x, p.y);
    };

    // AUDIO: sound effects and music.
    sol::table audio = s.lua.create_named_table("audio");

    // The volume may be left out. value_or(1.0f) is the value if there is one,
    // and otherwise 1.
    audio["play"] = [&s](const std::string& file, sol::optional<float> volume) {
        // If the file could not be loaded, this is null, and we stay silent.
        if (const Sound* sound = s.services.assets.GetSound(file))
            s.services.audio.play(*sound, volume.value_or(1.0f));
    };

    // In Lua:  audio.play_music("music.wav", 0.4)
    //
    // Repeats until audio.stop_music() is called. Doing this again with the
    // same file only changes the volume.
    audio["play_music"] = [&s](const std::string& file, sol::optional<float> volume) {
        if (const Sound* music = s.services.assets.GetSound(file))
            s.services.audio.playMusic(*music, volume.value_or(1.0f));
    };
    audio["stop_music"] = [&s] { s.services.audio.stopMusic(); };

    // Chooses which part of the level can be seen.
    sol::table camera = s.lua.create_named_table("camera");

    // In Lua:  camera.move(x, y), which puts that point in the middle.
    camera["move"] = [&s](float x, float y) { s.world.camera().center = {x, y}; };

    // A lambda without parameters may leave out the round brackets.
    camera["position"] = [&s] {
        return std::make_tuple(s.world.camera().center.x, s.world.camera().center.y);
    };

    // 1 is the normal size, 2 makes everything twice as large, and 0.5 shows
    // twice as much of the world.
    camera["zoom"] = [&s](float zoom) {
        // Zero would mean that the whole world fits into one point.
        if (!(zoom > 0)) throw std::runtime_error("the zoom must be more than zero");
        s.world.camera().pixelsPerUnit = Camera{}.pixelsPerUnit * zoom;
    };

    // Each piece of text has a name (its "slot"). Setting it again replaces it.
    sol::table hud = s.lua.create_named_table("hud");

    // In Lua:  hud.set("coins", "Coins 3")
    //
    // A slot is either in the list or in a place of its own, and never in both.
    hud["set"] = [&s](const std::string& slot, const std::string& text) {
        s.texts.erase(slot);
        s.hud[slot] = text;
    };

    // Puts text anywhere on the screen. Without options, it is in the middle.
    //
    // In Lua:
    //
    //     hud.text("end", "GAME OVER", { y = 0.3, color = { 255, 0, 0 } })
    //
    // The options are a table with names. That is easier to read than a long
    // row of numbers, and you can leave out whatever you do not need.
    hud["text"] = [&s](const std::string& slot, const std::string& text, sol::optional<sol::table> options) {
        HudText item;
        item.text = text;
        if (options) {
            item.place.x = readField<float>(*options, "x", item.place.x);
            item.place.y = readField<float>(*options, "y", item.place.y);
            item.size = readField<float>(*options, "size", item.size);
            const sol::table color = readField<sol::table>(*options, "color", sol::lua_nil);
            if (color.valid()) item.color = readColor(color);
        }
        if (!(item.size > 0)) throw std::runtime_error("the size of a text must be more than zero");
        s.hud.erase(slot);
        s.texts[slot] = item;
    };

    // Takes a text away again, wherever it is.
    hud["clear"] = [&s](const std::string& slot) {
        s.hud.erase(slot);
        s.texts.erase(slot);
    };

    // `game` is also an ordinary table. Values kept in it survive level
    // changes.
    sol::table game = s.lua.create_named_table("game");

    // Only makes a note of it. The level changes at the end of the update.
    game["load_level"] = [&s](const std::string& name) { s.nextLevel = name; };

    // Writes to the terminal, which is useful when you are looking for a
    // mistake.
    s.lua["log"] = [](const std::string& message) { logInfo("Lua: " + message); };
}

}  // namespace league
