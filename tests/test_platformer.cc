// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/test_platformer.cc
//
// Plays the real sample game, to prove that its levels can be finished.

#include <algorithm>

#include "check.h"
#include "core/engine.h"

// These tests are different from the others. The others check one part of the
// engine at a time, and are called UNIT TESTS. These run everything together,
// as a player would, and are called END-TO-END TESTS. You need both. When a
// unit test fails, you know which part is broken. When an end-to-end test
// fails, you know that a player would have noticed.
#include "script/script_scene.h"

using league::Config;
using league::Engine;
using league::Entity;
using league::EntityId;
using league::ScriptScene;
using league::Vec2;

namespace {

// Starts the platformer at a level of our choice.
//
// The TEST blocks at the end of this file are short, because all the hard work
// is done by the helpers that come first. That is worth copying: when a test
// reads like a story, anybody can check that it makes sense.
class Game {
public:
    // These are the settings of the real game, but without a window.
    static Config config() {
        Config c;
        c.headless = true;
        c.assetFolder = std::string(PLATFORMER_FOLDER) + "/assets";
        return c;
    }

    // PLATFORMER_FOLDER comes from tests/CMakeLists.txt. It is the real folder
    // of the game, so these tests use the very same scripts and levels as the
    // players.
    explicit Game(const std::string& level) : engine_(config()) {
        engine_.start(std::make_unique<ScriptScene>(PLATFORMER_FOLDER, level));
    }

    // Some short names for things that the tests use a lot. The player is
    // looked up again each time, because entities can move around in memory.
    ScriptScene& scene() { return static_cast<ScriptScene&>(engine_.current_scene()); }
    Entity& player() { return *scene().world().findTag("player"); }

    // Reads the text on the screen, just as a player would.
    const std::string& hud(const std::string& slot) { return scene().scripts().hud().at(slot); }
    const std::string& error() { return scene().scripts().error(); }
    void step(int count) { for (int i = 0; i < count; ++i) engine_.step(); }

    // Runs right, and jumps over anything in the way.
    //
    // A ROBOT PLAYER
    // It is very simple: always run to the right, and jump if something is in
    // the way. If even this robot can finish a level, then people can as well.
    void playOneStep() {
        // Everything below is measured from where the player is now.
        const Vec2 p = player().transform.position;

        // Is there something solid just in front of us?
        const bool blocked = scene().physics().raycast(p + Vec2{0.4f, -0.2f}, {1.2f, 0}).has_value();

        // Is there no floor just in front of us?
        const bool gap = !scene().physics().raycast(p + Vec2{0.5f, 0}, {0, -3});

        // Rays do not see spikes, because they are sensors. So look through all
        // the entities for some that are close, and in front of us.
        bool spikes = false;
        for (const Entity& e : scene().world().entities()) {
            const Vec2 d = e.transform.position - p;
            if (e.tag == "spikes" && d.x > 0 && d.x < 1.5f && std::abs(d.y) < 1) spikes = true;
        }

        // You can only jump from the ground.
        const bool jump = scene().physics().ground(player()) && (blocked || gap || spikes);

        // Press the keys, and let one step of the game pass. When "jump" is
        // false, the key is let go, so that the next press counts as a new one.
        engine_.input().simulate("right", true);
        engine_.input().simulate("jump", jump);
        engine_.step();
    }

    // Returns the engine that the game runs in.
    Engine& engine() { return engine_; }

private:
    Engine engine_;
};

void finishLevel(const std::string& level) {
    // A fresh game, which starts at this level.
    Game game(level);

    // We know that the level is finished when its flag has gone.
    const EntityId flag = game.scene().world().findTag("flag")->id;

    // 60 steps a second, for 60 seconds.
    constexpr int oneMinute = 60 * 60;
    int steps = 0;

    // How far to the right the robot has been.
    float furthest = 0;

    // Stop when the level is done, or after a minute, whichever comes first.
    //
    // Touching the flag loads the next level, which removes this flag.
    while (steps < oneMinute && game.scene().world().find(flag)) {
        game.playOneStep();
        furthest = std::max(furthest, game.player().transform.position.x);
        ++steps;
    }

    // If this fails, it helps to know how far the robot got.
    std::cout << "      " << level << ": " << steps / 60 << " s, reached x=" << furthest << std::endl;

    // It got there in time, and no script had a mistake.
    LEAGUE_CHECK(steps < oneMinute);
    LEAGUE_CHECK(game.error().empty());
}

}  // namespace

// Stand still for a second, and then jump once.
LEAGUE_TEST(Platformer, ThePlayerLandsAndCanJump) {
    Game game("level1");

    // The player starts a little above the ground, and needs a moment to land.
    game.step(60);
    LEAGUE_CHECK(game.error().empty());

    // The ground is 2 metres high, and the player's middle is half a metre
    // above their feet.
    const float floor = game.player().transform.position.y;
    LEAGUE_CHECK_NEAR(floor, 2.5f, 0.05f);

    // Press jump, and do not let go. That must be a single jump.
    game.engine().input().simulate("jump", true);

    // Keep track of the highest point during the next second.
    float highest = floor;

    // One second is enough for the whole jump, up and down again.
    for (int i = 0; i < 60; ++i) {
        game.step(1);
        highest = std::max(highest, game.player().transform.position.y);
    }

    // From physics: height = speed * speed / (2 * gravity), so 11.5 * 11.5 /
    // 50, which is about 2.6 metres.
    LEAGUE_CHECK_NEAR(highest - floor, 2.6f, 0.2f);
    LEAGUE_CHECK_NEAR(game.player().transform.position.y, floor, 0.05f);  // held: no second jump
}

// There are two coins close to the start.
LEAGUE_TEST(Platformer, WalkingCollectsCoins) {
    Game game("level1");

    // Hold the key for running to the right.
    game.engine().input().simulate("right", true);

    // A second and a quarter of running to the right.
    game.step(75);

    // The number on the screen comes from the script, so this checks the whole
    // chain: input, physics, sensors, Lua, and the text.
    LEAGUE_CHECK(game.hud("coins") == "Coins 2");
    LEAGUE_CHECK(game.error().empty());
}

// Put the player into the first gap, and wait.
LEAGUE_TEST(Platformer, FallingReturnsYouToTheStart) {
    Game game("level1");
    game.step(5);
    game.scene().physics().teleport(game.player(), {23.5f, 1});

    // Long enough to fall below the level, and to be put back at the start.
    game.step(90);

    // Exactly one death, and back at the place where the level began.
    LEAGUE_CHECK(game.hud("deaths") == "Deaths 1");
    LEAGUE_CHECK_NEAR(game.player().transform.position.x, 2.5f, 0.05f);
}

// Put the player right above a slime, and let them drop.
LEAGUE_TEST(Platformer, LandingOnASlimeSquashesIt) {
    Game game("level1");
    game.step(30);

    // There are two slimes in this level. We use the first one we find.
    Entity* slime = game.scene().world().findTag("slime");

    // Keep the id, and not the pointer, because the slime is about to vanish.
    const EntityId id = slime->id;
    game.scene().physics().teleport(game.player(), slime->transform.position + Vec2{0, 1});
    game.step(30);

    // The slime is gone, and the player is unharmed.
    LEAGUE_CHECK(game.scene().world().find(id) == nullptr);
    LEAGUE_CHECK(game.hud("deaths") == "Deaths 0");
}

// Stand on the platform without touching the controls. The distance between the
// two should hardly change, although both of them are moving.
LEAGUE_TEST(Platformer, AMovingPlatformCarriesThePlayer) {
    Game game("level1");
    game.step(5);

    // Find the moving platform, and put the player on top of it.
    const EntityId platform = game.scene().world().findTag("platform")->id;

    // How far the player is from the middle of the platform.
    const auto offset = [&] {
        return game.player().transform.position.x - game.scene().world().find(platform)->transform.position.x;
    };
    game.scene().physics().teleport(game.player(),
                                  game.scene().world().find(platform)->transform.position + Vec2{0, 0.8f});
    game.step(30);

    // After half a second they have settled. Note the distance, wait for four
    // seconds, and compare.
    const float before = offset();
    game.step(240);  // several turns
    LEAGUE_CHECK_NEAR(offset(), before, 0.5f);
    LEAGUE_CHECK(game.hud("deaths") == "Deaths 0");
}

// These two are the most useful tests of all. If you change a level, the speed
// or the gravity, they tell you whether the game can still be won.
LEAGUE_TEST(Platformer, Level1CanBeFinished) { finishLevel("level1"); }
LEAGUE_TEST(Platformer, Level2CanBeFinished) { finishLevel("level2"); }

// Wait for 20 seconds, and count what has dropped from the sky.
LEAGUE_TEST(Platformer, TheLastLevelFillsWithObjects) {
    Game game("level3");

    // Drops come every 0.4 seconds, so 40 of them take 16 seconds.
    game.step(60 * 20);
    LEAGUE_CHECK(game.error().empty());
    int objects = 0;

    // Count everything that is a crate or a ball. The spawner stops at 40.
    for (const Entity& e : game.scene().world().entities())
        if (e.tag == "crate" || e.tag == "ball") ++objects;
    LEAGUE_CHECK(objects == 40);
}

// Another bug that we once had: landing between two spikes counted twice.
LEAGUE_TEST(Platformer, TwoSpikesAtOnceAreOneDeath) {
    Game game("level1");
    game.step(5);

    // The player overlaps both of them at once, so the game is told about two
    // contacts in one step.
    //
    // The spikes are centred at 29.5 and 30.5, so this touches both together.
    game.scene().physics().teleport(game.player(), {30, 2.6f});
    game.step(10);
    LEAGUE_CHECK(game.hud("deaths") == "Deaths 1");
    LEAGUE_CHECK_NEAR(game.player().transform.position.x, 2.5f, 0.05f);
}
