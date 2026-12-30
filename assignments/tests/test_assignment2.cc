// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: assignments/tests/test_assignment2.cc
//
// Checks assignment 2, a bat for the platformer.
//
// The tests copy your platformer to a temporary folder, and add a level with
// one bat in it. You do not need to change this file, but do read it.

#include <algorithm>
#include <iostream>
#include <string>

#include "assignments/tests/temporary_game.h"
#include "engine/math/vec2.h"
#include "engine/world/entity.h"
#include "tests/check.h"
#include "tests/temporary_folder.h"

using league::Entity;
using league::EntityId;
using league::Vec2;

namespace {

// A room with a floor, a player on the left, and a bat high up in the middle.
const char* const kRoom = R"(
return {
    legend = { ["#"] = "grass", P = "player", b = "bat" },
    rows = {
        "                              ",
        "                              ",
        "                              ",
        "               b              ",
        "                              ",
        "                              ",
        "                              ",
        " P                            ",
        "##############################",
    },
}
)";

// Your platformer, with the room above as an extra level.
class BatGame : public TemporaryGame {
 public:
  BatGame() : TemporaryGame(PLATFORMER_FOLDER) {
    Write("levels/bat_room.lua", kRoom);
    Start("bat_room");
  }

  // Returns the bat, or null if there is none. Without a bat, nothing else
  // can be tested, so this also says what is wrong.
  Entity* bat() {
    Entity* found = scene().world().FindTag("bat");
    if (!found) {
      std::cerr << "there is no bat. The engine says: '" << error() << "'\n";
    }
    return found;
  }
  Entity& player() { return *scene().world().FindTag("player"); }
};

// Task 1 and 2. Watch the bat for twenty seconds.
LEAGUE_TEST(Assignment2, TheBatFliesBackAndForth) {
  BatGame game;
  const Entity* bat = game.bat();
  LEAGUE_CHECK(bat != nullptr);
  if (!bat) {
    return;
  }

  // Follow it, and remember how far it went in each direction.
  const EntityId id = bat->id;
  const Vec2 home = bat->transform.position;
  float left = 0, right = 0, up = 0, down = 0;
  for (int i = 0; i < 60 * 20; ++i) {
    game.Step();
    const Entity* now = game.scene().world().Find(id);
    LEAGUE_CHECK(now != nullptr);
    if (!now) {
      return;
    }
    const Vec2 offset = now->transform.position - home;
    left = std::min(left, offset.x);
    right = std::max(right, offset.x);
    down = std::min(down, offset.y);
    up = std::max(up, offset.y);
  }
  std::cout << "      left " << -left << ", right " << right << ", up " << up
            << ", down " << -down << "\n";

  // To both sides, but not too far.
  LEAGUE_CHECK(-left >= 1);
  LEAGUE_CHECK(right >= 1);
  LEAGUE_CHECK(-left <= 3);
  LEAGUE_CHECK(right <= 3);

  // It bobs up and down, and does not fall or drift away.
  LEAGUE_CHECK(up - down >= 0.3f);
  LEAGUE_CHECK(up <= 1.5f);
  LEAGUE_CHECK(-down <= 1.5f);
  LEAGUE_CHECK(game.error().empty());
}

// Task 3. Run into its side.
LEAGUE_TEST(Assignment2, TouchingTheBatHurts) {
  BatGame game;
  game.Step(5);
  const Entity* bat = game.bat();
  LEAGUE_CHECK(bat != nullptr);
  if (!bat) {
    return;
  }

  // Put the player to the left of the bat, and run to the right.
  const EntityId id = bat->id;
  game.scene().physics().Teleport(game.player(),
                                  bat->transform.position + Vec2{-1.1f, 0.1f});
  game.scene().physics().SetVelocity(game.player(), {7, 0});
  game.input().Simulate("right", true);
  game.Step(12);
  LEAGUE_CHECK(game.hud("deaths") == "Deaths 1");
  LEAGUE_CHECK(game.scene().world().Find(id) != nullptr);
  LEAGUE_CHECK(game.error().empty());
}

// Task 3, continued. Drop on top of it.
LEAGUE_TEST(Assignment2, LandingOnTheBatSquashesIt) {
  BatGame game;
  game.Step(5);
  const Entity* bat = game.bat();
  LEAGUE_CHECK(bat != nullptr);
  if (!bat) {
    return;
  }

  const EntityId id = bat->id;
  game.scene().physics().Teleport(game.player(),
                                  bat->transform.position + Vec2{0, 1.1f});
  game.Step(20);
  LEAGUE_CHECK(game.scene().world().Find(id) == nullptr);
  LEAGUE_CHECK(game.hud("deaths") == "Deaths 0");
  LEAGUE_CHECK(game.error().empty());
}

// Task 4. Look for a bat in every level of the real game.
LEAGUE_TEST(Assignment2, ThereIsABatInOneOfTheLevels) {
  int bats = 0;
  for (const std::string& file :
       league::ListFolder(std::string(PLATFORMER_FOLDER) + "/levels")) {
    // The name of the level is the file's name without ".lua".
    if (!file.ends_with(".lua")) {
      continue;
    }
    TemporaryGame game(PLATFORMER_FOLDER);
    game.Start(file.substr(0, file.size() - 4));

    // A level with a mistake in it is not loaded.
    LEAGUE_CHECK(game.error().empty());
    for (const Entity& e : game.scene().world().entities()) {
      if (e.tag == "bat") {
        ++bats;
      }
    }
  }
  LEAGUE_CHECK(bats > 0);
}

}  // namespace
