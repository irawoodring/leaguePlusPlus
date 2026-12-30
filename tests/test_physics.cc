// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/test_physics.cc
//
// Small experiments in an empty world.
//
// Each test builds a tiny scene, lets some time pass, and looks at where things
// have ended up. 60 steps are one second.

#include <utility>
#include <vector>

#include "engine/math/vec2.h"
#include "engine/systems/physics.h"
#include "engine/world/entity.h"
#include "engine/world/world.h"
#include "tests/check.h"

// Reminders for reading these tests:
// - a box's position is its middle, and not its corner
// - gravity is 25 metres per second, per second, downwards
// - the floor does not have to be at height 0. It is wherever we put it.

using league::Body;
using league::BodyType;
using league::Contact;
using league::Entity;
using league::EntityId;
using league::Physics;
using league::Vec2;
using league::World;

namespace {

// A TEST FIXTURE is a helper that sets up what many tests need. Here that is a
// world, its physics, and a list of every contact seen so far.
class Sandbox {
 public:
  // Return the parts that a test wants to look at.
  Physics& physics() { return physics_; }
  World& world() { return world_; }
  const std::vector<Contact>& seen() const { return seen_; }

  // Adds one box, and returns its id. "sensor" is false unless we say
  // otherwise.
  EntityId Add(BodyType type, Vec2 position, Vec2 size, bool sensor = false) {
    Entity e;
    e.transform.position = position;

    // Start with the default body, and then change what this test needs.
    e.body = Body{};
    e.body->type = type;
    e.body->size = size;
    e.body->sensor = sensor;

    // Hand the entity over to the world. From here on, "e" is empty. That
    // is why callers get an id, with which they can find the entity in the
    // world_.
    return world_.Spawn(std::move(e));
  }

  // Does the part of Engine::Step() that concerns the physics.
  void Run(int steps) {
    for (int i = 0; i < steps; ++i) {
      // Let new entities in, and then move everything by 1/60 of a
      // second.
      world_.Flush();
      physics_.Step(world_, 1.0f / 60);
      for (const Contact& c : physics_.contacts()) {
        seen_.push_back(c);
      }
    }
  }

 private:
  // The same two members as in Scene, and in the same order.
  Physics physics_;
  World world_;

  // Physics only remembers the contacts of the last step. We want to look at
  // all of them afterwards, so we collect them here.
  std::vector<Contact> seen_;
};

// Drop a box from a height of 4 metres onto a floor.
LEAGUE_TEST(Physics, ABoxFallsAndRestsOnTheFloor) {
  Sandbox s;

  // The floor is 10 wide and 1 high. The box is 1 by 1.
  const EntityId floor = s.Add(BodyType::kStatic, {0, 0}, {10, 1});
  const EntityId box = s.Add(BodyType::kDynamic, {0, 4}, {1, 1});

  // After two steps, it is still in the air.
  s.Run(2);
  LEAGUE_CHECK(!s.physics().Ground(*s.world().Find(box)));

  // Two seconds later, it has landed. The top of the floor is at 0.5, and
  // half the box is 0.5, so the middle of the box should be at 1.
  s.Run(120);
  LEAGUE_CHECK_NEAR(s.world().Find(box)->transform.position.y, 1, 0.03f);

  // The box stands on the floor.
  LEAGUE_CHECK(s.physics().Ground(*s.world().Find(box)) == floor);

  // Touching is not the same as standing on. The box is on the floor, but the
  // floor is not on the box, although it is the same contact for both.
  LEAGUE_CHECK(!s.physics().Ground(
      *s.world().Find(floor)));  // the floor is not standing on the box

  // They began to touch once, and stayed together. That is a single contact.
  LEAGUE_CHECK(s.seen().size() == 1);
  const Contact c = s.seen().at(0);

  // The normal points from a to b, but we do not know which of the two is a.
  // So turn it round if necessary. From the box, the floor is straight down.
  const float towards_floor = c.a == box ? c.normal.y : -c.normal.y;
  LEAGUE_CHECK_NEAR(towards_floor, -1, 0.01f);
}

// Drop a box through a coin. It should fall right through, but be noticed.
LEAGUE_TEST(Physics, SensorsReportButDoNotBlock) {
  Sandbox s;

  // The last value, "true", makes it a sensor.
  const EntityId coin = s.Add(BodyType::kStatic, {0, 2}, {1, 1}, true);
  const EntityId box = s.Add(BodyType::kDynamic, {0, 4}, {1, 1});

  // After one and a half seconds, the box is far below the coin.
  s.Run(90);
  LEAGUE_CHECK(s.world().Find(box)->transform.position.y < -2);
  LEAGUE_CHECK(s.seen().size() == 1);

  // The contact is marked as one with a sensor, and names both of them.
  LEAGUE_CHECK(s.seen().at(0).sensor && s.seen().at(0).a == coin &&
               s.seen().at(0).b == box);
}

// Look to the right, past a sensor, at a wall.
LEAGUE_TEST(Physics, RaycastFindsTheNearestSolidThing) {
  Sandbox s;

  // The sensor is closer than the wall. If rays could see it, they would stop
  // there. That was once a real bug, and enemies treated coins as floor.
  s.Add(BodyType::kStatic, {2, 0}, {1, 1}, true);  // a sensor: ignored
  const EntityId wall = s.Add(BodyType::kStatic, {5, 0}, {1, 1});

  // One step, so that the bodies are created.
  s.Run(1);

  // The wall's middle is at x = 5, so its left side is at 4.5. That side
  // faces us, so its normal points back to the left.
  const auto hit = s.physics().Raycast({0, 0}, {10, 0});
  LEAGUE_CHECK(hit && hit->entity == wall);
  LEAGUE_CHECK_NEAR(hit->point.x, 4.5f, 0.01f);
  LEAGUE_CHECK_NEAR(hit->normal.x, -1, 0.01f);

  // There is nothing to the left.
  LEAGUE_CHECK(!s.physics().Raycast({0, 0}, {-10, 0}));
}

LEAGUE_TEST(Physics, TeleportAndVelocity) {
  Sandbox s;
  const EntityId box = s.Add(BodyType::kDynamic, {0, 0}, {1, 1});

  // We set the speed before the box has ever been through a step. It must not
  // be lost.
  s.physics().SetVelocity(*s.world().Find(box),
                          {3, 0});  // before its first step

  // 3 metres a second, for one second, is 3 metres.
  s.Run(60);
  LEAGUE_CHECK_NEAR(s.world().Find(box)->transform.position.x, 3, 0.05f);

  // It should be at the new place at once, and stay there.
  s.physics().Teleport(*s.world().Find(box), {50, 50});
  s.Run(1);
  LEAGUE_CHECK_NEAR(s.world().Find(box)->transform.position.x, 50, 0.1f);

  // Something without a body. Asking it to move must do nothing, and must not
  // crash.
  const EntityId ghost = s.world().Spawn({});  // no body
  s.physics().SetVelocity(*s.world().Find(ghost), {1, 1});

  // It has no body, so it has no speed either.
  LEAGUE_CHECK(s.physics().Velocity(*s.world().Find(ghost)).x == 0);
}

// A REGRESSION TEST. We once had a bug here: a sleeping body that was moved
// stayed asleep, and hung in the air. Whenever you fix a bug, add a test for
// it, so that it can never come back without being noticed.
LEAGUE_TEST(Physics, TeleportWakesASleepingBody) {
  Sandbox s;
  s.Add(BodyType::kStatic, {0, 0}, {10, 1});

  // This box starts right on top of the floor, so it soon falls asleep.
  const EntityId box = s.Add(BodyType::kDynamic, {0, 1}, {1, 1});
  s.Run(120);  // long enough to fall asleep
  s.physics().Teleport(*s.world().Find(box), {0, 5});
  s.Run(20);

  // A third of a second later, it must have started to fall from 5.
  LEAGUE_CHECK(s.world().Find(box)->transform.position.y < 4.5f);
}

}  // namespace
