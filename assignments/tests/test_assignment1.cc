// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: assignments/tests/test_assignment1.cc
//
// Checks assignment 1, new rules for Pong, by playing the game.
//
// You do not need to change this file. Do read it, though. It shows exactly
// what is expected of your game.

#include <algorithm>
#include <cmath>
#include <iostream>

#include "check.h"
#include "core/engine.h"
#include "pong.h"

using league::Color;
using league::Config;
using league::Engine;
using league::Entity;
using league::Vec2;

namespace {

// The top of the court, in metres. It is "halfHeight" in pong.cc.
constexpr float courtTop = 5.6f;

// Starts Pong, and presses Space to get past the title.
class PongGame {
public:
    // What happened in the last step.
    enum class Event { Nothing, PlayerHit, ComputerHit, PlayerLostPoint, ComputerLostPoint };

    static Config config() {
        Config c;
        c.headless = true;
        c.assetFolder = std::string(PONG_FOLDER) + "/assets";
        return c;
    }
    PongGame() : engine_(config()) {
        engine_.start(pong::makePong());
        engine_.input().simulate("confirm", true);
        engine_.step();
        engine_.input().simulate("confirm", false);
    }

    // The title screen has no entities, but the game has.
    bool playing() { return !engine_.current_scene().world().entities().empty(); }

    // The last three things that start() spawns are the player, the computer
    // and the ball. Please keep it that way.
    Entity& fromEnd(size_t n) {
        auto& all = engine_.current_scene().world().entities();
        return all.at(all.size() - n);
    }
    Entity& ball() { return fromEnd(1); }
    Entity& computer() { return fromEnd(2); }
    Entity& player() { return fromEnd(3); }

    // Takes one step, and works out what happened by watching the ball.
    Event step() {
        const float before = ball().transform.position.x;
        engine_.step();

        // The game is over, so the ball has left the court on that side.
        if (!playing()) return before < 0 ? Event::PlayerLostPoint : Event::ComputerLostPoint;

        const float moved = ball().transform.position.x - before;

        // A jump of several metres means that the ball went back to the middle.
        if (std::abs(moved) > 2) return before < 0 ? Event::PlayerLostPoint : Event::ComputerLostPoint;

        // If it turned round, it was hit by the paddle on that side.
        const float lastDirection = direction;
        if (moved != 0) direction = moved;
        if (lastDirection < 0 && direction > 0) return Event::PlayerHit;
        if (lastDirection > 0 && direction < 0) return Event::ComputerHit;
        return Event::Nothing;
    }

    // Holds the key that moves the player's paddle towards the ball.
    void followBall() {
        const float difference = ball().transform.position.y - player().transform.position.y;
        engine_.input().simulate("up", difference > 0.2f);
        engine_.input().simulate("down", difference < -0.2f);
    }

    // Returns the engine that the game runs in.
    Engine& engine() { return engine_; }

private:
    Engine engine_;
    float direction = 0;
};

using Event = PongGame::Event;

bool sameColor(const Color& a, const Color& b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

// Every loop needs a limit, in case the game never ends.
constexpr int threeMinutes = 60 * 180;

}  // namespace

// Task 1. Nobody touches the controls, so the computer wins.
LEAGUE_TEST(Assignment1, TheFirstToThreePointsWins) {
    PongGame game;
    LEAGUE_CHECK(game.playing());

    // Count the points on both sides.
    int lostByPlayer = 0, lostByComputer = 0;
    for (int i = 0; i < threeMinutes && game.playing(); ++i) {
        const Event event = game.step();
        if (event == Event::PlayerLostPoint) ++lostByPlayer;
        if (event == Event::ComputerLostPoint) ++lostByComputer;
    }
    LEAGUE_CHECK(!game.playing());
    LEAGUE_CHECK(std::max(lostByPlayer, lostByComputer) == 3);
}

// Task 2. A robot plays for a minute, and watches the colour of the ball.
LEAGUE_TEST(Assignment1, TheBallTakesTheColourOfTheLastPaddle) {
    PongGame game;
    const Color white{255, 255, 255, 255};
    LEAGUE_CHECK(sameColor(game.ball().sprite->tint, white));

    // Count the hits, to be sure that we have really seen some.
    int playerHits = 0, computerHits = 0;

    // Only the first mistake of each kind is interesting, so count them, and
    // check once at the end.
    int wrongAfterHit = 0, notWhiteAfterPoint = 0;
    for (int i = 0; i < 60 * 60 && game.playing(); ++i) {
        game.followBall();
        const Event event = game.step();
        if (!game.playing()) break;

        const Color color = game.ball().sprite->tint;
        if (event == Event::PlayerHit) {
            ++playerHits;
            if (!sameColor(color, game.player().sprite->tint)) ++wrongAfterHit;
        } else if (event == Event::ComputerHit) {
            ++computerHits;
            if (!sameColor(color, game.computer().sprite->tint)) ++wrongAfterHit;
        } else if (event != Event::Nothing) {
            if (!sameColor(color, white)) ++notWhiteAfterPoint;
        }
    }
    LEAGUE_CHECK(playerHits > 0);
    LEAGUE_CHECK(computerHits > 0);
    LEAGUE_CHECK(wrongAfterHit == 0);
    LEAGUE_CHECK(notWhiteAfterPoint == 0);
}

// Task 3. Lose one point on purpose, and look at the paddles.
LEAGUE_TEST(Assignment1, LosingAPointMakesYourPaddleLonger) {
    PongGame game;
    LEAGUE_CHECK_NEAR(game.player().sprite->size.y, 2, 0.01f);

    // The computer might lose one first, so wait for the right event.
    int lostByComputer = 0;
    for (int i = 0; i < threeMinutes && game.playing(); ++i) {
        const Event event = game.step();
        if (event == Event::ComputerLostPoint) ++lostByComputer;
        if (event == Event::PlayerLostPoint) break;
    }
    LEAGUE_CHECK(game.playing());
    if (!game.playing()) return;

    LEAGUE_CHECK_NEAR(game.player().sprite->size.y, 2.4f, 0.01f);
    LEAGUE_CHECK_NEAR(game.computer().sprite->size.y, 2 + 0.4f * static_cast<float>(lostByComputer), 0.01f);
}

// Task 3, continued. A longer paddle must still stop exactly at the wall.
LEAGUE_TEST(Assignment1, ALongerPaddleStaysInsideTheCourt) {
    PongGame game;
    for (int i = 0; i < threeMinutes && game.playing(); ++i)
        if (game.step() == Event::PlayerLostPoint) break;
    LEAGUE_CHECK(game.playing());
    if (!game.playing()) return;

    // Hold "up" during the pause before the serve. That is long enough to reach
    // the wall from the middle.
    game.engine().input().simulate("up", true);
    for (int i = 0; i < 45; ++i) game.engine().step();
    const Entity& paddle = game.player();
    const float top = paddle.transform.position.y + paddle.sprite->size.y / 2;
    std::cout << "      the top of the paddle is at " << top << ", and the wall is at " << courtTop << "\n";
    LEAGUE_CHECK_NEAR(top, courtTop, 0.02f);
}
