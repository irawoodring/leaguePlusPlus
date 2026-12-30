// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/script/prefab.cc
//
// Turns a description written in Lua into an entity.
//
// In prefabs.lua, somebody writes this:
//
//     ball = {
//         tag = "ball",
//         body = { shape = "circle", size = { 1, 1 }, bounce = 0.7 },
//     }
//
// and here we read it, one value at a time. This is called DATA-DRIVEN design:
// new things can be added to a game without changing or compiling any C++.
//
// Every value may be left out, and then the default from entity.h is used.
// Mistakes are reported by ReadField() and RequireField(), which are explained
// in script_state.h.

#include <algorithm>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>

// AN EXAMPLE, FROM BEGINNING TO END
// A script calls world.spawn("ball", 4, 9). This is what happens:
// - bindings.cc receives the call, and calls SpawnPrefab() below
// - SpawnPrefab() looks up the table called "prefabs"
// - MakePrefab() finds "ball" in it, and starts with an empty Entity
// - ReadSprite() and ReadBody() fill in the parts that are described
// - world.spawn() puts the finished entity on the waiting list
// - at the end of the step, World::Flush() lets it into the world
#include "engine/math/shapes.h"
#include "engine/math/vec2.h"
#include "engine/script/script_state.h"
#include "engine/services/assets.h"
#include "engine/world/entity.h"

namespace league {

// Reads a list of two numbers, so {1, 2} in Lua becomes Vec2{1, 2}. Returns the
// fallback if the key is not there.
//
// For example, in "size = { 0.9, 0.9 }", the key is "size", and the result is
// Vec2{0.9, 0.9}. Lua counts from 1, so they are numbers 1 and 2.
static Vec2 ReadVec2(const sol::table& t, const char* key, Vec2 fallback) {
  // Three facts are passed to ReadField: which table to look in, which name
  // to look for, and what to use if it is not there (here, nothing at all).
  const sol::table pair = ReadField<sol::table>(t, key, sol::lua_nil);

  // A table that is not there counts as "not valid".
  if (!pair.valid()) {
    return fallback;
  }

  // If somebody writes "size = { 2 }", the second number is missing. Then
  // RequireField throws an error which says that '2' is missing.
  return {RequireField<float>(pair, 1), RequireField<float>(pair, 2)};
}

// Reads four numbers: x, y, width and height, in pixels.
//
// For example, { 32, 0, 16, 16 } is a square of 16 pixels, 32 from the left.
static Rect ReadRect(const sol::table& t) {
  return {RequireField<float>(t, 1), RequireField<float>(t, 2),
          RequireField<float>(t, 3), RequireField<float>(t, 4)};
}

// Reads red, green, blue and alpha.
//
// std::clamp keeps each of them between 0 and 255. Without that, 256 would not
// fit into 8 bits, and would turn into 0.
Color ReadColor(const sol::table& t) {
  // We need the same steps for all four, so they go into a small lambda. A
  // number that is left out counts as 255.
  const auto channel = [&](int i) {
    return static_cast<uint8_t>(std::clamp(ReadField<int>(t, i, 255), 0, 255));
  };
  return {channel(1), channel(2), channel(3), channel(4)};
}

// Reads everything about how an entity looks. "s" starts out with all the
// defaults, and we replace whatever the description mentions.
static Sprite ReadSprite(const sol::table& t, Assets& assets) {
  // Notice the pattern below: s.size = ReadVec2(t, "size", s.size). The
  // default is whatever s already has, so each default is written in only one
  // place.
  Sprite s;

  // Assets loads the picture, or finds it if it has been used before.
  const std::string file = ReadField<std::string>(t, "texture", "");

  // No file name is fine. The sprite is then a plain coloured box.
  if (!file.empty()) {
    s.texture = assets.GetTexture(file);
  }

  // Which part of the picture to use.
  const sol::table source = ReadField<sol::table>(t, "source", sol::lua_nil);
  if (source.valid()) {
    s.source = ReadRect(source);
  }

  // A colour to multiply the picture with.
  const sol::table tint = ReadField<sol::table>(t, "tint", sol::lua_nil);
  if (tint.valid()) {
    s.tint = ReadColor(tint);
  }

  // Its size in metres, and whether it is in front of or behind other things.
  s.size = ReadVec2(t, "size", s.size);
  s.layer = ReadField<int>(t, "layer", s.layer);

  // Animations are a table of tables, one for each name.
  const sol::table animations =
      ReadField<sol::table>(t, "animations", sol::lua_nil);
  if (animations.valid()) {
    // "key" is the name, such as "run", and "value" is its description.
    // They could be anything, because Lua does not check. So we do.
    for (const auto& [key, value] : animations) {
      // Both must be right: the name has to be text, and the description
      // has to be a table. "||" means that one mistake is enough to
      // complain.
      if (!key.is<std::string>() || !value.is<sol::table>()) {
        throw std::runtime_error(
            "animations must look like { name = { source = ... } }");
      }

      // At least one picture, and never a negative speed. Zero pictures
      // would mean dividing by zero later on.
      const sol::table description = value.as<sol::table>();

      // Read one animation, and store it under its name.
      Animation animation;
      animation.first_frame =
          ReadRect(RequireField<sol::table>(description, "source"));
      animation.frames =
          std::max(1, ReadField<int>(description, "frames", animation.frames));
      animation.fps =
          std::max(0.0f, ReadField<float>(description, "fps", animation.fps));

      // Now it can be found by its name, for example by world.animate()
      // in Lua.
      s.animations[key.as<std::string>()] = animation;
    }
  }

  // Which animation to start with, if any.
  s.playing = ReadField<std::string>(t, "play", "");
  return s;
}

// Turns a word into one of the values of our enum. If it is none of them, the
// message says what the choices are. A good error message tells people how to
// put things right.
static BodyType ReadBodyType(const std::string& name) {
  // Each "return" leaves the function at once, so no "else" is needed.
  if (name == "static") {
    return BodyType::kStatic;
  }
  if (name == "kinematic") {
    return BodyType::kKinematic;
  }
  if (name == "dynamic") {
    return BodyType::kDynamic;
  }

  // We only get here if none of the lines above matched.
  throw std::runtime_error(
      "body type must be static, kinematic or dynamic, not '" + name + "'");
}

// Turns a word into a shape, in the same way.
static BodyShape ReadBodyShape(const std::string& name) {
  if (name == "box") {
    return BodyShape::kBox;
  }
  if (name == "circle") {
    return BodyShape::kCircle;
  }
  if (name == "capsule") {
    return BodyShape::kCapsule;
  }
  throw std::runtime_error("body shape must be box, circle or capsule, not '" +
                           name + "'");
}

// Reads everything about how an entity moves and collides.
static Body ReadBody(const sol::table& t) {
  // The words in quotation marks are the ones that people write in
  // prefabs.lua.
  Body b;

  // What kind of body, what shape, and how large.
  b.type = ReadBodyType(ReadField<std::string>(t, "type", "dynamic"));
  b.shape = ReadBodyShape(ReadField<std::string>(t, "shape", "box"));
  b.size = ReadVec2(t, "size", b.size);

  // Box2D stops the whole program when it is given impossible values, so we
  // have to catch them before it sees them.
  if (b.size.x <= 0 || b.size.y <= 0) {
    throw std::runtime_error("body size must be more than zero");
  }

  // How it starts out moving, and what it is made of.
  b.velocity = ReadVec2(t, "velocity", b.velocity);
  b.density = ReadField<float>(t, "density", b.density);
  b.friction = ReadField<float>(t, "friction", b.friction);
  b.bounce = ReadField<float>(t, "bounce", b.bounce);

  // Special behaviour.
  b.gravity_scale = ReadField<float>(t, "gravity", b.gravity_scale);
  b.fixed_rotation = ReadField<bool>(t, "fixed_rotation", b.fixed_rotation);
  b.sensor = ReadField<bool>(t, "sensor", b.sensor);

  // None of these make sense below zero.
  if (b.density < 0 || b.friction < 0 || b.bounce < 0) {
    throw std::runtime_error("density, friction and bounce cannot be negative");
  }
  return b;
}

// Now put the parts together into one entity.
Entity MakePrefab(ScriptState& s, const sol::table& prefabs,
                  const std::string& name, Vec2 position, int repeat_x) {
  // Find the recipe by its name.
  const sol::table description =
      ReadField<sol::table>(prefabs, name, sol::lua_nil);

  // Probably a spelling mistake, in a level or in a script.
  if (!description.valid()) {
    throw std::runtime_error("prefabs.lua has no prefab named '" + name + "'");
  }

  // If any part of it is wrong, we want to add the prefab's name to the
  // message. "the value of 'size' has the wrong type" does not help much if
  // you have twenty prefabs.
  try {
    // Start with an empty bag, and add the parts that are mentioned.
    Entity e;

    // Where to put it, and its label.
    e.transform.position = position;
    e.tag = ReadField<std::string>(description, "tag", "");

    // Does it have a picture? If so, add a Sprite component.
    const sol::table sprite =
        ReadField<sol::table>(description, "sprite", sol::lua_nil);
    if (sprite.valid()) {
      e.sprite = ReadSprite(sprite, s.services.assets);
      e.sprite->repeat_x = repeat_x;
    }

    // Does it have a body? If so, add a Body component.
    const sol::table body =
        ReadField<sol::table>(description, "body", sol::lua_nil);
    if (body.valid()) {
      e.body = ReadBody(body);

      // A floor of ten tiles in a row has one body that is ten times as
      // wide.
      e.body->size.x *= static_cast<float>(repeat_x);
    }

    // Does it have a script? If so, add a Script component.
    const std::string script =
        ReadField<std::string>(description, "script", "");

    // "Script{script}" makes a Script component that holds this name.
    if (!script.empty()) {
      e.script = Script{script};
    }

    // All done. The entity is complete, but it is not in the world yet.
    return e;
  } catch (const std::exception& error) {
    // Say which prefab the mistake is in, then pass the error on.
    throw std::runtime_error("in prefab '" + name + "': " + error.what());
  }
}

// Scripts know this function as world.spawn().
EntityId SpawnPrefab(ScriptState& s, const std::string& name, Vec2 position) {
  const sol::object prefabs = s.lua["prefabs"];  // set by LoadLevel
  if (!prefabs.is<sol::table>()) {
    throw std::runtime_error("no level has been loaded yet");
  }
  return s.world.Spawn(MakePrefab(s, prefabs.as<sol::table>(), name, position));
}

}  // namespace league
