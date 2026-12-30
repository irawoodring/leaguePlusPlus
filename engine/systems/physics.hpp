// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/systems/physics.hpp
//
// Makes things fall, collide and bounce.
//
// Good physics is hard, so we use a library called Box2D, which is found in
// many real games. This class is a WRAPPER around it: it hides the details, and
// offers a few functions that suit our engine.
//
// A SYSTEM is code that works on every entity with certain components. Physics
// works on those that have a Body. The components are only data, and the
// systems are the behaviour.

#ifndef LEAGUE_ENGINE_SYSTEMS_PHYSICS_HPP_
#define LEAGUE_ENGINE_SYSTEMS_PHYSICS_HPP_
#include <box2d/id.h>

#include <optional>
#include <vector>

#include "world/world.hpp"

namespace eng {

// Two entities that started touching during the last step. It tells the game
// about a collision, so that it can react: pick up the coin, or lose a life.
//
// A NORMAL is an arrow, one unit long, that points straight out of a surface.
// The normal of a flat floor points up.
struct Contact {
    EntityId a = 0, b = 0;
    Vec2 normal;          // points from a towards b. Zero for sensors.
    bool sensor = false;  // true if either one is a sensor
};

// The answer to a raycast: what was hit, where exactly, and which way the
// surface is facing.
struct RayHit {
    EntityId entity = 0;
    Vec2 point;
    Vec2 normal;
};

// Wraps a Box2D world. Box2D decides where bodies are, and we copy the result
// into each Transform. To move a body, change its velocity or use teleport().
// Writing to Transform has no effect on it.
//
// The class owns a Box2D world, and follows the ownership pattern that is
// described in window.hpp.
class Physics {
public:
    // Creates an empty Box2D world with this gravity, in metres per second, per
    // second.
    //
    // Real gravity is about -10. Jumping feels slow and floaty with that, so
    // most platform games, including ours, use much more.
    explicit Physics(Vec2 gravity = {0, -25});

    // Destroys the Box2D world, and every body that is still in it.
    ~Physics();
    Physics(const Physics&) = delete;
    Physics& operator=(const Physics&) = delete;

    // Moves everything forward in time by dt seconds. "dt" is short for "delta
    // time", which is the usual name for a small amount of time.
    void step(World& world, float dt);

    // Returns everything that began to touch in the last step. This only
    // reports the moment they first touch, and not every step while they stay
    // together.
    const std::vector<Contact>& contacts() const { return found; }

    // Returns the current speed and direction, in metres per second. Returns
    // zero for an entity that has no body.
    Vec2 velocity(Entity& entity);

    // Changes the speed and direction. Does nothing for an entity that has no
    // body, and neither does impulse().
    void setVelocity(Entity& entity, Vec2 velocity);

    // Gives a sudden push, like a kick. Heavy things react less than light
    // ones.
    void impulse(Entity& entity, Vec2 impulse);

    // Puts the entity somewhere else at once, without passing anything on the
    // way. This works with or without a body.
    void teleport(Entity& entity, Vec2 position);

    // Returns the entity that this one is standing on, if any. This is how a
    // game finds out whether the player is allowed to jump.
    std::optional<EntityId> ground(Entity& entity);

    // Returns the first solid thing between `from` and `from + ray`, if any.
    // Sensors are ignored.
    //
    // A RAYCAST is like shining a laser pointer: it tells you what the light
    // lands on. Enemies use it to see walls, holes and players.
    std::optional<RayHit> raycast(Vec2 from, Vec2 ray) const;

private:
    // Creates the Box2D body for an entity, if it needs one and has none yet.
    void ensureBody(Entity& entity);

    // Copies Box2D's list of new contacts into ours.
    void collectContacts();

    // Box2D's name for our world, and the contacts from the last step.
    b2WorldId id;
    std::vector<Contact> found;
};

}  // namespace eng

#endif  // LEAGUE_ENGINE_SYSTEMS_PHYSICS_HPP_
