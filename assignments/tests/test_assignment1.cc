// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: assignments/tests/test_assignment1.cc
//
// Checks assignment 1, new rules for Pong, by playing the game.
//
// You do not need to change this file. Do read it, though. It shows exactly
// what is expected of your game.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <string>

#include "engine/core/engine.h"
#include "engine/math/shapes.h"
#include "engine/math/vec2.h"
#include "engine/world/entity.h"
#include "samples/pong/pong.h"
#include "tests/check.h"

using league::Color;
using league::Config;
using league::Engine;
using league::Entity;
using league::Vec2;

namespace {

// The top of the court, in metres. It is "kHalfHeight" in pong.cc.
constexpr float kCourtTop = 5.6f;

// Starts Pong, and presses Space to get past the title.
class PongGame {
 public:
  // What happened in the last step.
  enum class Event {
    kNothing,
    kPlayerHit,
    kComputerHit,
    kPlayerLostPoint,
    kComputerLostPoint
  };

  static Config Settings() {
    Config c;
    c.headless = true;
    c.asset_folder = std::string(PONG_FOLDER) + "/assets";
    return c;
  }
  PongGame() : engine_(Settings()) {
    engine_.Start(pong::MakePong());
    engine_.input().Simulate("confirm", true);
    engine_.Step();
    engine_.input().Simulate("confirm", false);
  }

  // The title screen has no entities, but the game has.
  bool Playing() { return !engine_.current_scene().world().entities().empty(); }

  // The last three things that Start() spawns are the player, the computer
  // and the ball. Please keep it that way.
  Entity& FromEnd(size_t n) {
    auto& all = engine_.current_scene().world().entities();
    return all.at(all.size() - n);
  }
  Entity& ball() { return FromEnd(1); }
  Entity& computer() { return FromEnd(2); }
  Entity& player() { return FromEnd(3); }

  // Takes one step, and works out what happened by watching the ball.
  Event Step() {
    const float before = ball().transform.position.x;
    engine_.Step();

    // The game is over, so the ball has left the court on that side.
    if (!Playing()) {
      return before < 0 ? Event::kPlayerLostPoint : Event::kComputerLostPoint;
    }

    const float moved = ball().transform.position.x - before;

    // A jump of several metres means that the ball went back to the middle.
    if (std::abs(moved) > 2) {
      return before < 0 ? Event::kPlayerLostPoint : Event::kComputerLostPoint;
    }

    // If it turned round, it was hit by the paddle on that side.
    const float last_direction = direction_;
    if (moved != 0) {
      direction_ = moved;
    }
    if (last_direction < 0 && direction_ > 0) {
      return Event::kPlayerHit;
    }
    if (last_direction > 0 && direction_ < 0) {
      return Event::kComputerHit;
    }
    return Event::kNothing;
  }

  // Holds the key that moves the player's paddle towards the ball.
  void FollowBall() {
    const float difference =
        ball().transform.position.y - player().transform.position.y;
    engine_.input().Simulate("up", difference > 0.2f);
    engine_.input().Simulate("down", difference < -0.2f);
  }

  // Returns the engine that the game runs in.
  Engine& engine() { return engine_; }

 private:
  Engine engine_;
  float direction_ = 0;
};

using Event = PongGame::Event;

bool SameColor(const Color& a, const Color& b) {
  return a.r == b.r && a.g == b.g && a.b == b.b;
}

// Every loop needs a limit, in case the game never ends.
constexpr int kThreeMinutes = 60 * 180;

// Task 1. Nobody touches the controls, so the computer wins.
LEAGUE_TEST(Assignment1, TheFirstToThreePointsWins) {
  PongGame game;
  LEAGUE_CHECK(game.Playing());

  // Count the points on both sides.
  int lost_by_player = 0, lost_by_computer = 0;
  for (int i = 0; i < kThreeMinutes && game.Playing(); ++i) {
    const Event event = game.Step();
    if (event == Event::kPlayerLostPoint) {
      ++lost_by_player;
    }
    if (event == Event::kComputerLostPoint) {
      ++lost_by_computer;
    }
  }
  LEAGUE_CHECK(!game.Playing());
  LEAGUE_CHECK(std::max(lost_by_player, lost_by_computer) == 3);
}

// Task 2. A robot plays for a minute, and watches the colour of the ball.
LEAGUE_TEST(Assignment1, TheBallTakesTheColourOfTheLastPaddle) {
  PongGame game;
  const Color white{255, 255, 255, 255};
  LEAGUE_CHECK(SameColor(game.ball().sprite->tint, white));

  // Count the hits, to be sure that we have really seen some.
  int player_hits = 0, computer_hits = 0;

  // Only the first mistake of each kind is interesting, so count them, and
  // check once at the end.
  int wrong_after_hit = 0, not_white_after_point = 0;
  for (int i = 0; i < 60 * 60 && game.Playing(); ++i) {
    game.FollowBall();
    const Event event = game.Step();
    if (!game.Playing()) {
      break;
    }

    const Color color = game.ball().sprite->tint;
    if (event == Event::kPlayerHit) {
      ++player_hits;
      if (!SameColor(color, game.player().sprite->tint)) {
        ++wrong_after_hit;
      }
    } else if (event == Event::kComputerHit) {
      ++computer_hits;
      if (!SameColor(color, game.computer().sprite->tint)) {
        ++wrong_after_hit;
      }
    } else if (event != Event::kNothing) {
      if (!SameColor(color, white)) {
        ++not_white_after_point;
      }
    }
  }
  LEAGUE_CHECK(player_hits > 0);
  LEAGUE_CHECK(computer_hits > 0);
  LEAGUE_CHECK(wrong_after_hit == 0);
  LEAGUE_CHECK(not_white_after_point == 0);
}

// Task 3. Lose one point on purpose, and look at the paddles.
LEAGUE_TEST(Assignment1, LosingAPointMakesYourPaddleLonger) {
  PongGame game;
  LEAGUE_CHECK_NEAR(game.player().sprite->size.y, 2, 0.01f);

  // The computer might lose one first, so wait for the right event.
  int lost_by_computer = 0;
  for (int i = 0; i < kThreeMinutes && game.Playing(); ++i) {
    const Event event = game.Step();
    if (event == Event::kComputerLostPoint) {
      ++lost_by_computer;
    }
    if (event == Event::kPlayerLostPoint) {
      break;
    }
  }
  LEAGUE_CHECK(game.Playing());
  if (!game.Playing()) {
    return;
  }

  LEAGUE_CHECK_NEAR(game.player().sprite->size.y, 2.4f, 0.01f);
  LEAGUE_CHECK_NEAR(game.computer().sprite->size.y,
                    2 + 0.4f * static_cast<float>(lost_by_computer), 0.01f);
}

// Task 3, continued. A longer paddle must still stop exactly at the wall.
LEAGUE_TEST(Assignment1, ALongerPaddleStaysInsideTheCourt) {
  PongGame game;
  for (int i = 0; i < kThreeMinutes && game.Playing(); ++i) {
    if (game.Step() == Event::kPlayerLostPoint) {
      break;
    }
  }
  LEAGUE_CHECK(game.Playing());
  if (!game.Playing()) {
    return;
  }

  // Hold "up" during the pause before the serve. That is long enough to reach
  // the wall from the middle.
  game.engine().input().Simulate("up", true);
  for (int i = 0; i < 45; ++i) {
    game.engine().Step();
  }
  const Entity& paddle = game.player();
  const float top = paddle.transform.position.y + paddle.sprite->size.y / 2;
  std::cout << "      the top of the paddle is at " << top
            << ", and the wall is at " << kCourtTop << "\n";
  LEAGUE_CHECK_NEAR(top, kCourtTop, 0.02f);
}

}  // namespace
