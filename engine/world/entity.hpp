// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/world/entity.hpp
//
// What the things in a game are made of.
//
// An ENTITY is anything in the game world: the player, a coin, a wall, or an
// invisible trigger. You might expect a class for each kind, such as Player or
// Coin. Many people start that way, with a family tree of classes, but it soon
// gets stuck. If there is a Swimmer and a Flyer, where does a duck go?
//
// So we use COMPOSITION instead: an entity is a bag of optional parts, called
// COMPONENTS. Something with a Sprite can be seen. Something with a Body can
// bump into things. Something with a Script can act. A duck simply has all the
// parts that it needs.

#ifndef LEAGUE_ENGINE_WORLD_ENTITY_HPP_
#define LEAGUE_ENGINE_WORLD_ENTITY_HPP_

// Box2D is the physics library. This small header only defines its id numbers,
// which is all we need here.
#include <box2d/id.h>

#include <cstdint>
#include <map>
#include <optional>
#include <string>

#include "math/shapes.hpp"

namespace eng {

// Only used as a pointer below, so the name is enough.
class Texture;

// Entities are named by number, never by pointer: an id can safely outlive the
// entity it refers to. Zero means "no entity". Ids are never reused.
//
// "using" gives a type a second name. An EntityId is only a whole number (of 32
// bits, never negative), but the name tells the reader what it is for.
using EntityId = std::uint32_t;

// Where something is, and how far it is turned. Every entity has one.
struct Transform {
    Vec2 position;
    float rotation = 0;  // radians, counter-clockwise
};

// A row of pictures in one image, shown one after another.
struct Animation {
    Rect firstFrame;  // later frames follow to the right in the image
    int frames = 1;

    // "Frames per second": how many of those pictures to show each second.
    float fps = 8;
};

// The component that makes an entity visible. A SPRITE is a flat picture that
// can move around.
struct Sprite {
    const Texture* texture = nullptr;  // owned by Assets. Null draws a plain box.
    Rect source;                       // used when there is no animation playing
    Vec2 size{1, 1};                   // metres
    int repeatX = 1;                   // draw this many copies side by side
    Color tint;
    bool flipX = false;
    int layer = 0;  // higher layers are drawn on top

    // All the animations it knows, by name, such as "run" and "jump". Then the
    // one playing now, and for how many seconds it has been playing. If
    // "playing" is empty, we simply draw "source".
    std::map<std::string, Animation> animations;
    std::string playing;
    float time = 0;
};

// The ways in which a body can move.
//
// An ENUM is a type with a short list of possible values, each with a name.
// BodyType::Static is much clearer than a mysterious number such as 0.
//
// - Static:    never moves. Use it for floors and walls.
// - Kinematic: moves exactly as told, and nothing can push it. Use it for
//              moving platforms.
// - Dynamic:   falls, bounces and gets pushed. Use it for crates and players.
enum class BodyType { Static, Kinematic, Dynamic };

// The outlines a body can have. A capsule is a tube with round ends, like a
// pill. It is a popular shape for characters, because it slides smoothly over
// small bumps.
enum class BodyShape { Box, Circle, Capsule };

// Owns a Box2D body, and destroys it when the entity goes away. It can be moved
// but not copied, so an Entity can be moved but not copied too.
//
// Here is the ownership pattern from window.hpp again, with one difference.
// This object must be MOVABLE. Entities live in a std::vector, and a growing
// vector has to move its contents to a larger piece of memory.
//
// COPYING AND MOVING
// This is one of the harder ideas in C++. Take your time, and come back to it
// later if you need to. You can write games without knowing the details.
//
// - COPYING makes a second one, like photocopying a page. Afterwards there are
//   two. That is forbidden here, since two owners would both destroy the same
//   body.
// - MOVING hands it over, like passing on a key. The old holder is left with
//   nothing, so there is still only one owner.
//
// Usually C++ copies. To move something that has a name, we have to say so:
//
//     Entity coin;
//     world.spawn(coin);             // Error! An Entity cannot be copied.
//     world.spawn(std::move(coin));  // Fine. The world has it now.
//
// WHAT DOES std::move DO?
// The name is misleading, because std::move does not move anything! It only
// gives permission. It says: "I have finished with this, so you may take what
// is inside". The function that receives it does the real moving.
//
// It also does not move an object to another place on the screen. That is a job
// for Physics::teleport().
//
// THREE RULES
// - After std::move(x), do not use x again, unless you give it a new value
//   first. The variable still exists, but you cannot rely on what is in it.
// - You do not need it for something without a name, such as the result of a
//   function. Nobody else could be using that, so C++ moves it by itself.
// - Do not write "return std::move(x);" for a local variable. "return x;" is
//   enough, and is often faster.
class BodyHandle {
public:
    // Makes an empty handle, which owns nothing.
    BodyHandle() = default;

    // Takes ownership of a body that Box2D has just created.
    explicit BodyHandle(b2BodyId bodyId) : id(bodyId) {}

    // Destroys the body in Box2D's world, if there is one.
    ~BodyHandle();

    // Take over the body of another handle, which is left with nothing, or with
    // our old body.
    //
    // ADVANCED: you can skip these two functions for now. They are the "real
    // moving" that is mentioned above. We have to write them ourselves, because
    // only we know that a body must never have two owners.
    //
    // How to read "BodyHandle&& other":
    // - One "&" is a reference to something that somebody still wants to keep.
    // - Two "&" is a reference to something that may be emptied. It is what
    //   std::move gives us. (It has nothing to do with the "&&" that means
    //   "and".)
    //
    // The first function is the MOVE CONSTRUCTOR. It makes a new handle out of
    // an old one:
    //
    //     BodyHandle b = std::move(a);
    //
    // The second is the MOVE ASSIGNMENT. It replaces a handle that already
    // exists:
    //
    //     b = std::move(a);
    //
    // Since we wrote these, C++ no longer offers to copy a BodyHandle. That is
    // just what we want, so we do not even need the "= delete" lines from
    // window.hpp.
    //
    // "noexcept" promises that they never throw an exception. A std::vector
    // looks for this promise. When it moves everything to a larger piece of
    // memory, a failure half way would leave it in pieces.
    BodyHandle(BodyHandle&& other) noexcept;
    BodyHandle& operator=(BodyHandle&& other) noexcept;

    // Returns Box2D's id for the body. It has no value if the body has not been
    // created yet, and exists() tells you which.
    b2BodyId get() const { return id; }
    bool exists() const { return B2_IS_NON_NULL(id); }

private:
    b2BodyId id = b2_nullBodyId;
};

// The component that lets an entity move and collide. Physics reads these
// values once, when it creates the real body. After that, use the functions in
// Physics to change it.
struct Body {
    BodyType type = BodyType::Dynamic;
    BodyShape shape = BodyShape::Box;

    // Physical size, in metres.
    Vec2 size{1, 1};

    // Its speed and direction at the start, in metres per second.
    Vec2 velocity;

    // What the material is like:
    // - density:  how heavy it is for its size
    // - friction: 0 is ice, 1 is rubber
    // - bounce:   0 is a sandbag, 1 is a perfect bouncy ball
    float density = 1;
    float friction = 0.6f;
    float bounce = 0;

    // 0 makes it float, and 2 makes it fall twice as hard.
    float gravityScale = 1;

    // Keeps it upright. Without this, a player would topple over like a
    // skittle.
    bool fixedRotation = false;
    bool sensor = false;  // reports contacts, but nothing bumps into it

    // The real body inside Box2D. It is empty until Physics fills it in.
    BodyHandle handle;
};

// The component that gives an entity behaviour. It holds only the name of a Lua
// file. The script layer does the rest, so this file does not need to know
// anything about Lua.
struct Script {
    std::string name;  // "player" means scripts/player.lua
};

// An entity is a bag of optional parts. What it is made of decides what it
// does.
//
// Because Body cannot be copied, an Entity cannot be copied either. Use
// std::move(entity) to hand one over. See BodyHandle, further up, for what that
// means.
struct Entity {
    EntityId id = 0;

    // False once it has been destroyed. It is really removed a little later, in
    // World::flush().
    bool alive = true;

    // A label chosen by the game, such as "coin". It lets a script ask "what
    // did I just touch?".
    std::string tag;
    Transform transform;
    Transform previous;  // where it was one step ago, for smooth drawing

    // The components. Each one may be there or not. Use it like this:
    //
    //     if (entity.sprite) entity.sprite->flipX = true;
    std::optional<Sprite> sprite;
    std::optional<Body> body;
    std::optional<Script> script;
};

}  // namespace eng

#endif  // LEAGUE_ENGINE_WORLD_ENTITY_HPP_
