// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/test_pong.cc
//
// Plays Pong, faster than any human could.
//
// Without a window, there is no need to wait for the clock. So three minutes of
// play take only a moment.

#include <cmath>

#include "check.h"
#include "core/engine.h"
#include "pong.h"

using league::Config;
using league::Engine;
using league::Entity;
using league::Vec2;

namespace {

// Starts Pong, and presses Space to get past the title.
class PongGame {
public:
    // "static" lets us call this before the PongGame exists. We have to,
    // because the engine needs these settings in order to be made.
    static Config config() {
        Config c;
        c.headless = true;
        c.assetFolder = std::string(PONG_FOLDER) + "/assets";
        return c;
    }
    PongGame() : engine_(config()) {
        engine_.start(pong::makePong());

        // We are on the title screen, so begin the game.
        press("confirm");
    }

    // Presses a key, lets the game notice it, and lets go again.
    void press(const std::string& action) {
        engine_.input().simulate(action, true);
        engine_.step();
        engine_.input().simulate(action, false);
    }

    // Returns true during a game. The title screen has no entities, but the
    // game has the net, the paddles and the ball.
    bool playing() { return !engine_.current_scene().world().entities().empty(); }

    // The ball is spawned last, and the player's paddle is third from last.
    //
    // "auto&" is a reference to the list, whatever its exact type is. at() is
    // like square brackets, but it throws an error if the number is too large.
    Entity& fromEnd(size_t n) {
        auto& all = engine_.current_scene().world().entities();
        return all.at(all.size() - n);
    }

    // Two short names, which make the tests easy to read.
    Vec2 ball() { return fromEnd(1).transform.position; }

    // The player's paddle.
    Vec2 paddle() { return fromEnd(3).transform.position; }

    // Returns the engine that the game runs in.
    Engine& engine() { return engine_; }

private:
    Engine engine_;
};

}  // namespace

// Leave the controls alone. The computer should win, sooner or later.
LEAGUE_TEST(Pong, APlayerWhoDoesNothingLoses) {
    PongGame game;

    // Make sure that the game really has started. Otherwise the loop below
    // would end at once, and the test would prove nothing.
    LEAGUE_CHECK(game.playing());

    // Always give a loop like this a limit. If the game had a bug and never
    // ended, the test would run for ever.
    int steps = 0;
    while (game.playing() && steps < 60 * 180) {
        game.engine().step();
        ++steps;
    }

    // The computer has won, and we are back at the title.
    LEAGUE_CHECK(!game.playing());  // back at the title screen

    // Start a second game, to see that everything was set up afresh.
    game.press("confirm");
    LEAGUE_CHECK(game.playing());  // and it can be played again
}

// Now play properly: a simple robot moves the paddle to follow the ball.
LEAGUE_TEST(Pong, TheBallCanBeReturnedAndStaysInTheCourt) {
    PongGame game;

    // How often we have hit the ball back.
    int returns = 0;
    float lastX = 0, lastDirection = 1;

    // Thirty seconds of play.
    for (int i = 0; i < 60 * 30 && game.playing(); ++i) {
        // Is the ball above us, or below us?
        const float difference = game.ball().y - game.paddle().y;

        // Hold the key that brings us closer. If the ball is almost level with
        // us, hold neither, or the paddle would tremble.
        game.engine().input().simulate("up", difference > 0.2f);
        game.engine().input().simulate("down", difference < -0.2f);
        game.engine().step();

        // That step may have ended the game, and then there is no ball to look
        // at.
        if (!game.playing()) break;

        const Vec2 ball = game.ball();

        // Wherever it goes, the ball must not leave the court by more than one
        // step.
        LEAGUE_CHECK(std::abs(ball.x) <= 10.5f);
        LEAGUE_CHECK(std::abs(ball.y) <= 5.7f);

        // It was going left, and now it goes right, near our side. So we hit
        // it.
        const float direction = ball.x - lastX;
        if (direction > 0 && lastDirection < 0 && ball.x < -7) ++returns;

        // Between two points, the ball rests for a moment. Then its direction
        // is 0, and we keep the last one that meant something.
        if (direction != 0) lastDirection = direction;
        lastX = ball.x;
    }

    // In half a minute, a robot that follows the ball should manage at least
    // three.
    LEAGUE_CHECK(returns >= 3);
}
