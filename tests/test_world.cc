// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/test_world.cc
//
// Checks that entities come and go as they should.
//
// These tests are about the rules at the top of world.h. Read that first.

// Only the last test needs this, to ask Box2D about a body.
#include <box2d/box2d.h>

#include "check.h"
#include "systems/physics.h"
#include "world/world.h"

using league::Body;
using league::Entity;
using league::EntityId;
using league::Physics;
using league::World;

// A new entity joins the list at flush(), and not before.
LEAGUE_TEST(World, SpawningWaitsForFlush) {
    World world;

    // The {} makes an entity with nothing in it.
    const EntityId id = world.spawn({});
    LEAGUE_CHECK(world.entities().empty());

    // A script often spawns something and then changes it straight away.
    LEAGUE_CHECK(world.find(id) != nullptr);  // but it can be found at once

    // Now it moves from the waiting list to the real one.
    world.flush();
    LEAGUE_CHECK(world.entities().size() == 1);

    // And we get the right one, not just any entity.
    LEAGUE_CHECK(world.find(id)->id == id);
}

// This is the mistake that the waiting list prevents. Without it, spawning in
// the middle of the loop could crash.
LEAGUE_TEST(World, SpawningInsideALoopIsSafe) {
    World world;

    // Start with 100 entities.
    for (int i = 0; i < 100; ++i) world.spawn({});
    world.flush();

    // "e.id % 2 == 0" is true for even numbers, which is every second entity.
    for (Entity& e : world.entities()) {
        // Each of them makes one more, and every second one is destroyed.
        world.spawn({});
        if (e.id % 2 == 0) world.destroy(e.id);
    }
    world.flush();

    // 100 at the start, plus 100 new ones, minus 50 destroyed.
    LEAGUE_CHECK(world.entities().size() == 150);
}

// Remove the middle one of three, and check that its neighbours survive.
LEAGUE_TEST(World, DestroyedEntitiesCannotBeFound) {
    World world;
    const EntityId first = world.spawn({}), second = world.spawn({}), third = world.spawn({});
    world.flush();

    // We do it twice, because two things may well hit the same enemy at once.
    world.destroy(second);
    world.destroy(second);  // twice is harmless

    // It cannot be found from the moment it is destroyed, even before flush().
    LEAGUE_CHECK(world.find(second) == nullptr);
    world.flush();

    // The first and the third are still there, and the second is not.
    LEAGUE_CHECK(world.find(first) && !world.find(second) && world.find(third));

    // 0 is never the id of an entity.
    LEAGUE_CHECK(world.find(0) == nullptr);

    // If ids were used again, a script that still remembered the old one would
    // suddenly be talking about something completely different.
    LEAGUE_CHECK(world.spawn({}) != second);  // ids are not reused
}

// This checks BodyHandle: when an entity goes, its body has to go too, and that
// must not happen any earlier.
LEAGUE_TEST(World, BodiesLiveExactlyAsLongAsEntities) {
    // In the same order as in Scene, so that the world is destroyed first.
    Physics physics;
    World world;
    Entity e;

    // Give the entity a body with the default settings.
    e.body = Body{};

    // Hand it over. The body must survive this move, and several more below.
    const EntityId id = world.spawn(std::move(e));

    // If moving an entity went wrong, the body would be destroyed too early,
    // and the next CHECK would fail.
    for (int i = 0; i < 50; ++i) world.spawn({});  // makes the vector move things
    world.flush();

    // The first step creates the body in Box2D.
    physics.step(world, 1.0f / 60);

    // Keep the Box2D id, so that we can still ask about it afterwards.
    const b2BodyId body = world.find(id)->body->handle.id();
    LEAGUE_CHECK(b2Body_IsValid(body));

    // Destroy the entity, and ask Box2D whether the body is still there.
    world.destroy(id);
    world.flush();
    LEAGUE_CHECK(!b2Body_IsValid(body));
}
