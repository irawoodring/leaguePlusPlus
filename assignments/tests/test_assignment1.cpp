// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: assignments/tests/test_assignment1.cpp
//
// Checks assignment 1, new rules for Pong, by playing the game.
//
// You do not need to change this file. Do read it, though. It shows exactly
// what is expected of your game.

#include <algorithm>
#include <cmath>
#include <iostream>

#include "check.hpp"
#include "core/engine.hpp"
#include "pong.hpp"

using eng::Color;
using eng::Config;
using eng::Engine;
using eng::Entity;
using eng::Vec2;

namespace {

// The top of the court, in metres. It is "halfHeight" in pong.cpp.
constexpr float courtTop = 5.6f;

// Starts Pong, and presses Space to get past the title.
struct PongGame {
    Engine engine;

    // What happened in the last step.
    enum class Event { Nothing, PlayerHit, ComputerHit, PlayerLostPoint, ComputerLostPoint };

    static Config config() {
        Config c;
        c.headless = true;
        c.assetFolder = std::string(PONG_FOLDER) + "/assets";
        return c;
    }
    PongGame() : engine(config()) {
        engine.start(makePong());
        engine.getInput().simulate("confirm", true);
        engine.step();
        engine.getInput().simulate("confirm", false);
    }

    // The title screen has no entities, but the game has.
    bool playing() { return !engine.currentScene().world.entities().empty(); }

    // The last three things that start() spawns are the player, the computer
    // and the ball. Please keep it that way.
    Entity& fromEnd(std::size_t n) {
        auto& all = engine.currentScene().world.entities();
        return all.at(all.size() - n);
    }
    Entity& ball() { return fromEnd(1); }
    Entity& computer() { return fromEnd(2); }
    Entity& player() { return fromEnd(3); }

    // Takes one step, and works out what happened by watching the ball.
    Event step() {
        const float before = ball().transform.position.x;
        engine.step();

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
        engine.getInput().simulate("up", difference > 0.2f);
        engine.getInput().simulate("down", difference < -0.2f);
    }

private:
    float direction = 0;
};

using Event = PongGame::Event;

bool sameColor(const Color& a, const Color& b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

// Every loop needs a limit, in case the game never ends.
constexpr int threeMinutes = 60 * 180;

}  // namespace

// Task 1. Nobody touches the controls, so the computer wins.
TEST(assignment1, the_first_to_three_points_wins) {
    PongGame game;
    CHECK(game.playing());

    // Count the points on both sides.
    int lostByPlayer = 0, lostByComputer = 0;
    for (int i = 0; i < threeMinutes && game.playing(); ++i) {
        const Event event = game.step();
        if (event == Event::PlayerLostPoint) ++lostByPlayer;
        if (event == Event::ComputerLostPoint) ++lostByComputer;
    }
    CHECK(!game.playing());
    CHECK(std::max(lostByPlayer, lostByComputer) == 3);
}

// Task 2. A robot plays for a minute, and watches the colour of the ball.
TEST(assignment1, the_ball_takes_the_colour_of_the_last_paddle) {
    PongGame game;
    const Color white{255, 255, 255, 255};
    CHECK(sameColor(game.ball().sprite->tint, white));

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
    CHECK(playerHits > 0);
    CHECK(computerHits > 0);
    CHECK(wrongAfterHit == 0);
    CHECK(notWhiteAfterPoint == 0);
}

// Task 3. Lose one point on purpose, and look at the paddles.
TEST(assignment1, losing_a_point_makes_your_paddle_longer) {
    PongGame game;
    CHECK_NEAR(game.player().sprite->size.y, 2, 0.01f);

    // The computer might lose one first, so wait for the right event.
    int lostByComputer = 0;
    for (int i = 0; i < threeMinutes && game.playing(); ++i) {
        const Event event = game.step();
        if (event == Event::ComputerLostPoint) ++lostByComputer;
        if (event == Event::PlayerLostPoint) break;
    }
    CHECK(game.playing());
    if (!game.playing()) return;

    CHECK_NEAR(game.player().sprite->size.y, 2.4f, 0.01f);
    CHECK_NEAR(game.computer().sprite->size.y, 2 + 0.4f * static_cast<float>(lostByComputer), 0.01f);
}

// Task 3, continued. A longer paddle must still stop exactly at the wall.
TEST(assignment1, a_longer_paddle_stays_inside_the_court) {
    PongGame game;
    for (int i = 0; i < threeMinutes && game.playing(); ++i)
        if (game.step() == Event::PlayerLostPoint) break;
    CHECK(game.playing());
    if (!game.playing()) return;

    // Hold "up" during the pause before the serve. That is long enough to reach
    // the wall from the middle.
    game.engine.getInput().simulate("up", true);
    for (int i = 0; i < 45; ++i) game.engine.step();
    const Entity& paddle = game.player();
    const float top = paddle.transform.position.y + paddle.sprite->size.y / 2;
    std::cout << "      the top of the paddle is at " << top << ", and the wall is at " << courtTop << "\n";
    CHECK_NEAR(top, courtTop, 0.02f);
}
