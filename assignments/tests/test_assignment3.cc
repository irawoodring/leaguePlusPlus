// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: assignments/tests/test_assignment3.cc
//
// Checks assignment 3, a new function for the engine.
//
// The function is called from Lua, in the same way as a game would use it. So
// this file compiles even before you have written it.

#include <string>

#include "check.h"
#include "temporary_game.h"

using league::Entity;

namespace {

// A level with one "counter", which runs the given Lua code once, and three
// coins.
class CountingGame : public TemporaryGame {
public:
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
LEAGUE_TEST(Assignment3, CountsTheEntitiesWithATag) {
    CountingGame game("hud.set('coins', 'n=' .. world.count('coin'))"
                      " hud.set('counters', 'n=' .. world.count('counter'))");
    LEAGUE_CHECK(game.error().empty());
    LEAGUE_CHECK(game.hud("coins") == "n=3");
    LEAGUE_CHECK(game.hud("counters") == "n=1");
}

// Nothing has this tag, and that is not a mistake.
LEAGUE_TEST(Assignment3, AnUnknownTagCountsAsZero) {
    CountingGame game("hud.set('n', 'n=' .. world.count('dragon'))");
    LEAGUE_CHECK(game.error().empty());
    LEAGUE_CHECK(game.hud("n") == "n=0");
}

// A destroyed entity stays in the list until the end of the step, but it must
// not be counted any more.
LEAGUE_TEST(Assignment3, DestroyedEntitiesDoNotCount) {
    CountingGame game("world.destroy(world.find('coin'))"
                      " hud.set('n', 'n=' .. world.count('coin'))");
    LEAGUE_CHECK(game.error().empty());
    LEAGUE_CHECK(game.hud("n") == "n=2");
}

// A new entity waits in another list until the end of the step, but it must be
// counted at once.
LEAGUE_TEST(Assignment3, NewEntitiesCountAtOnce) {
    CountingGame game("world.spawn('coin', 1, 1)"
                      " hud.set('n', 'n=' .. world.count('coin'))");
    LEAGUE_CHECK(game.error().empty());
    LEAGUE_CHECK(game.hud("n") == "n=4");
}

// Task 3. Use it in the platformer.
LEAGUE_TEST(Assignment3, ThePlatformerShowsHowManyCoinsAreLeft) {
    TemporaryGame game(PLATFORMER_FOLDER);
    game.start("level1");
    game.step();

    // Count the coins ourselves, in case you have changed the level.
    int coins = 0;
    for (const Entity& e : game.scene().world().entities())
        if (e.tag == "coin") ++coins;
    LEAGUE_CHECK(coins > 0);
    LEAGUE_CHECK(game.hud("left") == "Left " + std::to_string(coins));

    // Run to the right, past the first coins.
    game.input().simulate("right", true);
    game.step(75);
    int remaining = 0;
    for (const Entity& e : game.scene().world().entities())
        if (e.tag == "coin") ++remaining;
    LEAGUE_CHECK(remaining < coins);
    LEAGUE_CHECK(game.hud("left") == "Left " + std::to_string(remaining));
    LEAGUE_CHECK(game.error().empty());
}
