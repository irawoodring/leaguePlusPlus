// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: assignments/tests/test_assignment3.cpp
//
// Checks assignment 3, a new function for the engine.
//
// The function is called from Lua, in the same way as a game would use it. So
// this file compiles even before you have written it.

#include <string>

#include "check.hpp"
#include "temporary_game.hpp"

using eng::Entity;

namespace {

// A level with one "counter", which runs the given Lua code once, and three
// coins.
struct CountingGame : TemporaryGame {
    explicit CountingGame(const std::string& code) {
        write("scripts/counter.lua", "local C = {}\nfunction C:start()\n" + code + "\nend\nreturn C\n");
        write("prefabs.lua",
              "return { counter = { tag = 'counter', script = 'counter' }, coin = { tag = 'coin' } }");
        write("levels/one.lua", "return { legend = { C = 'counter', c = 'coin' }, rows = { 'C c c c' } }");
        start("one");
        step();
    }
};

}  // namespace

// Task 1 and 2. The simplest case.
TEST(assignment3, counts_the_entities_with_a_tag) {
    CountingGame game("hud.set('coins', 'n=' .. world.count('coin'))"
                      " hud.set('counters', 'n=' .. world.count('counter'))");
    CHECK(game.error().empty());
    CHECK(game.hud("coins") == "n=3");
    CHECK(game.hud("counters") == "n=1");
}

// Nothing has this tag, and that is not a mistake.
TEST(assignment3, an_unknown_tag_counts_as_zero) {
    CountingGame game("hud.set('n', 'n=' .. world.count('dragon'))");
    CHECK(game.error().empty());
    CHECK(game.hud("n") == "n=0");
}

// A destroyed entity stays in the list until the end of the step, but it must
// not be counted any more.
TEST(assignment3, destroyed_entities_do_not_count) {
    CountingGame game("world.destroy(world.find('coin'))"
                      " hud.set('n', 'n=' .. world.count('coin'))");
    CHECK(game.error().empty());
    CHECK(game.hud("n") == "n=2");
}

// A new entity waits in another list until the end of the step, but it must be
// counted at once.
TEST(assignment3, new_entities_count_at_once) {
    CountingGame game("world.spawn('coin', 1, 1)"
                      " hud.set('n', 'n=' .. world.count('coin'))");
    CHECK(game.error().empty());
    CHECK(game.hud("n") == "n=4");
}

// Task 3. Use it in the platformer.
TEST(assignment3, the_platformer_shows_how_many_coins_are_left) {
    TemporaryGame game(PLATFORMER_FOLDER);
    game.start("level1");
    game.step();

    // Count the coins ourselves, in case you have changed the level.
    int coins = 0;
    for (const Entity& e : game.scene().world.entities())
        if (e.tag == "coin") ++coins;
    CHECK(coins > 0);
    CHECK(game.hud("left") == "Left " + std::to_string(coins));

    // Run to the right, past the first coins.
    game.input().simulate("right", true);
    game.step(75);
    int remaining = 0;
    for (const Entity& e : game.scene().world.entities())
        if (e.tag == "coin") ++remaining;
    CHECK(remaining < coins);
    CHECK(game.hud("left") == "Left " + std::to_string(remaining));
    CHECK(game.error().empty());
}
