// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: assignments/tests/test_assignment2.cpp
//
// Checks assignment 2, a bat for the platformer.
//
// The tests copy your platformer to a temporary folder, and add a level with
// one bat in it. You do not need to change this file, but do read it.

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>

#include "check.hpp"
#include "temporary_game.hpp"

using eng::Entity;
using eng::EntityId;
using eng::Vec2;

namespace {

// A room with a floor, a player on the left, and a bat high up in the middle.
const char* const room = R"(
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
struct BatGame : TemporaryGame {
    BatGame() : TemporaryGame(PLATFORMER_FOLDER) {
        write("levels/bat_room.lua", room);
        start("bat_room");
    }

    // Returns the bat, or null if there is none. Without a bat, nothing else
    // can be tested, so this also says what is wrong.
    Entity* bat() {
        Entity* found = scene().world.findTag("bat");
        if (!found) std::cerr << "there is no bat. The engine says: '" << error() << "'\n";
        return found;
    }
    Entity& player() { return *scene().world.findTag("player"); }
};

}  // namespace

// Task 1 and 2. Watch the bat for twenty seconds.
TEST(assignment2, the_bat_flies_back_and_forth) {
    BatGame game;
    const Entity* bat = game.bat();
    CHECK(bat != nullptr);
    if (!bat) return;

    // Follow it, and remember how far it went in each direction.
    const EntityId id = bat->id;
    const Vec2 home = bat->transform.position;
    float left = 0, right = 0, up = 0, down = 0;
    for (int i = 0; i < 60 * 20; ++i) {
        game.step();
        const Entity* now = game.scene().world.find(id);
        CHECK(now != nullptr);
        if (!now) return;
        const Vec2 offset = now->transform.position - home;
        left = std::min(left, offset.x);
        right = std::max(right, offset.x);
        down = std::min(down, offset.y);
        up = std::max(up, offset.y);
    }
    std::cout << "      left " << -left << ", right " << right << ", up " << up << ", down " << -down << "\n";

    // To both sides, but not too far.
    CHECK(-left >= 1);
    CHECK(right >= 1);
    CHECK(-left <= 3);
    CHECK(right <= 3);

    // It bobs up and down, and does not fall or drift away.
    CHECK(up - down >= 0.3f);
    CHECK(up <= 1.5f);
    CHECK(-down <= 1.5f);
    CHECK(game.error().empty());
}

// Task 3. Run into its side.
TEST(assignment2, touching_the_bat_hurts) {
    BatGame game;
    game.step(5);
    const Entity* bat = game.bat();
    CHECK(bat != nullptr);
    if (!bat) return;

    // Put the player to the left of the bat, and run to the right.
    const EntityId id = bat->id;
    game.scene().physics.teleport(game.player(), bat->transform.position + Vec2{-1.1f, 0.1f});
    game.scene().physics.setVelocity(game.player(), {7, 0});
    game.input().simulate("right", true);
    game.step(12);
    CHECK(game.hud("deaths") == "Deaths 1");
    CHECK(game.scene().world.find(id) != nullptr);
    CHECK(game.error().empty());
}

// Task 3, continued. Drop on top of it.
TEST(assignment2, landing_on_the_bat_squashes_it) {
    BatGame game;
    game.step(5);
    const Entity* bat = game.bat();
    CHECK(bat != nullptr);
    if (!bat) return;

    const EntityId id = bat->id;
    game.scene().physics.teleport(game.player(), bat->transform.position + Vec2{0, 1.1f});
    game.step(20);
    CHECK(game.scene().world.find(id) == nullptr);
    CHECK(game.hud("deaths") == "Deaths 0");
    CHECK(game.error().empty());
}

// Task 4. Look for a bat in every level of the real game.
TEST(assignment2, there_is_a_bat_in_one_of_the_levels) {
    int bats = 0;
    for (const auto& file : std::filesystem::directory_iterator(std::string(PLATFORMER_FOLDER) + "/levels")) {
        if (file.path().extension() != ".lua") continue;
        TemporaryGame game(PLATFORMER_FOLDER);
        game.start(file.path().stem().string());

        // A level with a mistake in it is not loaded.
        CHECK(game.error().empty());
        for (const Entity& e : game.scene().world.entities())
            if (e.tag == "bat") ++bats;
    }
    CHECK(bats > 0);
}
