// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/test_world.cc
//
// Checks that entities come and go as they should.
//
// These tests are about the rules at the top of world.h. Read that first.

// Only the last test needs this, to ask Box2D about a body.
#include <box2d/box2d.h>

#include <utility>

#include "engine/systems/physics.h"
#include "engine/world/entity.h"
#include "engine/world/world.h"
#include "tests/check.h"

using league::Body;
using league::Entity;
using league::EntityId;
using league::Physics;
using league::World;

namespace {

// A new entity joins the list at Flush(), and not before.
LEAGUE_TEST(World, SpawningWaitsForFlush) {
  World world;

  // The {} makes an entity with nothing in it.
  const EntityId id = world.Spawn({});
  LEAGUE_CHECK(world.entities().empty());

  // A script often spawns something and then changes it straight away.
  LEAGUE_CHECK(world.Find(id) != nullptr);  // but it can be found at once

  // Now it moves from the waiting list to the real one.
  world.Flush();
  LEAGUE_CHECK(world.entities().size() == 1);

  // And we get the right one, not just any entity.
  LEAGUE_CHECK(world.Find(id)->id == id);
}

// This is the mistake that the waiting list prevents. Without it, spawning in
// the middle of the loop could crash.
LEAGUE_TEST(World, SpawningInsideALoopIsSafe) {
  World world;

  // Start with 100 entities.
  for (int i = 0; i < 100; ++i) {
    world.Spawn({});
  }
  world.Flush();

  // "e.id % 2 == 0" is true for even numbers, which is every second entity.
  for (Entity& e : world.entities()) {
    // Each of them makes one more, and every second one is destroyed.
    world.Spawn({});
    if (e.id % 2 == 0) {
      world.Destroy(e.id);
    }
  }
  world.Flush();

  // 100 at the start, plus 100 new ones, minus 50 destroyed.
  LEAGUE_CHECK(world.entities().size() == 150);
}

// Remove the middle one of three, and check that its neighbours survive.
LEAGUE_TEST(World, DestroyedEntitiesCannotBeFound) {
  World world;
  const EntityId first = world.Spawn({}), second = world.Spawn({}),
                 third = world.Spawn({});
  world.Flush();

  // We do it twice, because two things may well hit the same enemy at once.
  world.Destroy(second);
  world.Destroy(second);  // twice is harmless

  // It cannot be found from the moment it is destroyed, even before Flush().
  LEAGUE_CHECK(world.Find(second) == nullptr);
  world.Flush();

  // The first and the third are still there, and the second is not.
  LEAGUE_CHECK(world.Find(first) && !world.Find(second) && world.Find(third));

  // 0 is never the id of an entity.
  LEAGUE_CHECK(world.Find(0) == nullptr);

  // If ids were used again, a script that still remembered the old one would
  // suddenly be talking about something completely different.
  LEAGUE_CHECK(world.Spawn({}) != second);  // ids are not reused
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
  const EntityId id = world.Spawn(std::move(e));

  // If moving an entity went wrong, the body would be destroyed too early,
  // and the next CHECK would fail.
  for (int i = 0; i < 50; ++i) {
    world.Spawn({});  // makes the vector move things
  }
  world.Flush();

  // The first step creates the body in Box2D.
  physics.Step(world, 1.0f / 60);

  // Keep the Box2D id, so that we can still ask about it afterwards.
  const b2BodyId body = world.Find(id)->body->handle.id();
  LEAGUE_CHECK(b2Body_IsValid(body));

  // Destroy the entity, and ask Box2D whether the body is still there.
  world.Destroy(id);
  world.Flush();
  LEAGUE_CHECK(!b2Body_IsValid(body));
}

}  // namespace
