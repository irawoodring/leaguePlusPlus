// physics.hpp: makes things fall, collide and bounce.
//
// Good physics is hard, so we use a library called Box2D, which is found
// in many real games. This class is a WRAPPER around it: it hides the
// details, and offers a few functions that suit our engine.
//
// A SYSTEM is code that works on every entity with certain components.
// Physics works on those that have a Body. The components are only data,
// and the systems are the behaviour.

#pragma once
#include <box2d/id.h>

#include <optional>
#include <vector>

#include "world/world.hpp"

namespace eng {

// Tells the game about a collision, so that it can react: pick up the
// coin, or lose a life. A NORMAL is an arrow, one unit long, that points
// straight out of a surface. The normal of a flat floor points up.
//
// Two entities started touching during the last step.
struct Contact {
    EntityId a = 0, b = 0;
    Vec2 normal;          // points from a towards b. Zero for sensors.
    bool sensor = false;  // true if either one is a sensor
};

// The answer to a raycast: what was hit, where exactly, and
// which way the surface is facing.
struct RayHit {
    EntityId entity = 0;
    Vec2 point;
    Vec2 normal;
};

// The class owns a Box2D world, and follows the ownership pattern
// that is described in window.hpp.
//
// Wraps a Box2D world. Box2D decides where bodies are, and we copy the result
// into each Transform. To move a body, change its velocity or use teleport().
// Writing to Transform has no effect on it.
class Physics {
public:
    // Real gravity is about -10. Jumping feels slow and floaty with that,
    // so most platform games, including ours, use much more.
    explicit Physics(Vec2 gravity = {0, -25});
    ~Physics();
    Physics(const Physics&) = delete;
    Physics& operator=(const Physics&) = delete;

    // Moves everything forward in time by dt seconds. "dt" is short for
    // "delta time", which is the usual name for a small amount of time.
    void step(World& world, float dt);

    // Everything that began to touch in the last step. This
    // only reports the moment they first touch, and not every
    // step while they stay together.
    const std::vector<Contact>& contacts() const { return found; }

    // The current speed and direction.
    //
    // These do nothing (or return zero) for an entity that has no body.
    Vec2 velocity(Entity& entity);
    void setVelocity(Entity& entity, Vec2 velocity);

    // A sudden push, like a kick. Heavy things
    // react less than light ones.
    void impulse(Entity& entity, Vec2 impulse);

    // Puts it somewhere else at once, without
    // passing anything on the way.
    void teleport(Entity& entity, Vec2 position);

    // This is how a game finds out whether the player is allowed to jump.
    //
    // The entity this one is standing on, if any.
    std::optional<EntityId> ground(Entity& entity);

    // A RAYCAST is like shining a laser pointer: it tells you what the
    // light lands on. Enemies use it to see walls, holes and players.
    //
    // The first solid thing between `from` and `from + ray`.
    std::optional<RayHit> raycast(Vec2 from, Vec2 ray) const;

private:
    // Creates the Box2D body for an entity, if it
    // needs one and has none yet.
    void ensureBody(Entity& entity);

    // Copies Box2D's list of new contacts into ours.
    void collectContacts();

    b2WorldId id;
    std::vector<Contact> found;
};

}  // namespace eng
