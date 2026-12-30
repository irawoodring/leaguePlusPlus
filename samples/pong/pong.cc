// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/pong/pong.cc
//
// A complete game, written in C++.
//
// HOW THE GAME IS ORGANISED
// - TitleScene shows a message, and waits for Space.
// - PlayScene is the game itself. When someone wins, it changes back to a
//   TitleScene, which shows the result.
//
// A good way to read it: start with PlayScene::Start(), which sets up the
// court, and go on to PlayScene::Update(), which holds the rules. Then try
// changing the numbers just below!
//
// Pong: the week 6 milestone. It uses the World, Scene, Input and Renderer, and
// a hand-written collision test. There is no Box2D and no Lua here.

#include "samples/pong/pong.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>

#include "engine/core/scene.h"
#include "engine/math/shapes.h"
#include "engine/math/vec2.h"
#include "engine/services/assets.h"
#include "engine/services/audio.h"
#include "engine/services/input.h"
#include "engine/services/renderer.h"
#include "engine/services/services.h"
#include "engine/world/entity.h"

// These are USING-DECLARATIONS. Each lets us write one name without its
// surname: Vec2 instead of league::Vec2. The list also shows a reader exactly
// what this file takes from the engine.
//
// You will often see "using namespace std;" in other people's code. That brings
// in every name at once, including ones you have never heard of, and one of
// them may clash with yours. So we never do it. And we keep these lines out of
// headers, because they would affect every file that includes the header.  This
// is called "Polluting the Namespace" and it is a jerk-move.  It makes it very
// hard for people using your code to figure out why their code suddenly stopped
// working.  DON'T DO IT.
using league::Box;
using league::Color;
using league::Entity;
using league::EntityId;
using league::Length;
using league::Normalize;
using league::Renderer;
using league::Scene;
using league::Separation;
using league::Services;
using league::Sound;
using league::Sprite;
using league::Vec2;

// A namespace without a name keeps everything inside it private to this file.
namespace pong {
namespace {

// The middle of the court is (0, 0). So the left edge is at x = -10, and the
// right edge is at x = 10. Speeds are in metres per second.
constexpr float kHalfWidth = 10;  // the court, in metres
constexpr float kHalfHeight = 5.6f;
constexpr float kPaddleSpeed = 9;
constexpr float kBallSpeed = 9;

// The first to reach this many points wins.
constexpr int kWinningScore = 5;

// Returns a title screen that shows this message.
//
// The two scenes each need to create the other, but one of them has to come
// first in the file. This line promises that MakeTitle() exists further down.
std::unique_ptr<Scene> MakeTitle(const std::string& message);

// Draws text in the middle of the screen, `y` pixels from the top. Half of the
// space that is left over goes to the left of the text.
void DrawCentered(Renderer& r, float y, const std::string& text, float scale) {
  r.DrawText({(r.screen_size().x - Renderer::TextWidth(text, scale)) / 2, y},
             text, scale);
}

// Returns a coloured block. Everything in Pong is one: the paddles, the ball
// and the net. Position and size are in metres.
Entity MakeBlock(Vec2 position, Vec2 size, Color color) {
  Entity e;
  e.transform.position = position;

  // Give it a Sprite with no picture, which is drawn as a plain box.
  e.sprite = Sprite{};
  e.sprite->size = size;
  e.sprite->tint = color;

  // An Entity cannot be copied, but returning one is fine. C++ hands it to
  // the caller. Do not write "return std::move(e)". It is not needed here,
  // and can even be slower.
  return e;
}

// Returns the area that a block covers, for the collision test in shapes.h.
Box BoxOf(const Entity& e) {
  return {e.transform.position, e.sprite->size * 0.5f};
}

// The game itself. When somebody wins, it changes back to a TitleScene.
class PlayScene : public Scene {
 public:
  // Sets up the court. This runs once, at the start of each game.
  void Start(Services&) override {
    set_background({18, 22, 34, 255});

    // The net is eleven short blocks, one above the other.
    for (int i = -5; i <= 5; ++i) {
      world().Spawn(MakeBlock({0, static_cast<float>(i)}, {0.08f, 0.5f},
                              {70, 80, 110, 255}));
    }

    // The player is on the left, in blue, and the computer on the right, in
    // orange.
    //
    // Keep the ids of the things that we need to find again later.
    player_ =
        world().Spawn(MakeBlock({-9, 0}, {0.35f, 2}, {110, 200, 255, 255}));
    computer_ =
        world().Spawn(MakeBlock({9, 0}, {0.35f, 2}, {255, 150, 110, 255}));
    ball_ =
        world().Spawn(MakeBlock({0, 0}, {0.35f, 0.35f}, {255, 255, 255, 255}));

    // The first ball goes to the right, towards the computer.
    Serve(1);
  }

  // Applies the rules. This runs 60 times a second.
  void Update(Services& services, float dt) override {
    // Look up the three things that move.
    //
    // Safe to hold for this function only: nothing here spawns or destroys.
    Entity& p = *world().Find(player_);
    Entity& c = *world().Find(computer_);
    Entity& b = *world().Find(ball_);

    // Distance is speed multiplied by time. Axis() is -1, 0 or 1, for down,
    // still or up. So this moves the paddle the right way, or not at all.
    MovePaddle(p, services.input.Axis("vertical") * kPaddleSpeed * dt);

    // How far does the computer have to go? And how far can it go in one
    // step?
    //
    // The computer follows the ball, but is slower than the player.
    const float distance = b.transform.position.y - c.transform.position.y;

    // At 0.6 of the player's speed, it can be beaten. Try 0.9 for a real
    // challenge, or 0.3 for an easy win.
    const float reach = kPaddleSpeed * 0.6f * dt;

    // std::clamp keeps a number between two limits. So the paddle goes
    // straight to the ball if it is close, and otherwise as far as it can.
    MovePaddle(c, std::clamp(distance, -reach, reach));

    // Before each serve there is a short pause, so that everyone is ready.
    if (serve_delay_ > 0) {
      serve_delay_ -= dt;
      return;
    }

    // Move the ball. This is why Vec2 has its own + and *.
    b.transform.position += velocity_ * dt;

    // y * velocity.y is positive when both have the same sign: above the
    // middle and going up, or below it and going down. That means it is
    // moving outwards.
    //
    // Walls: turn back only if moving outwards, or the ball could get
    // stuck.
    const float y = b.transform.position.y;
    if (std::abs(y) > kHalfHeight - 0.2f && y * velocity_.y > 0) {
      velocity_.y = -velocity_.y;
      Play(services, "bounce.wav");
    }

    // Check the ball against both paddles.
    for (const Entity* paddle : {&p, &c}) {
      HitPaddle(services, b, *paddle);
    }

    // The ball has left the court, so somebody has scored.
    if (std::abs(b.transform.position.x) > kHalfWidth) {
      const bool player_scored = b.transform.position.x > 0;

      // Choose one of the two scores, and add one to it.
      ++(player_scored ? player_score_ : computer_score_);

      // Let the players hear it as well as see it.
      Play(services, "score.wav");

      // Back to the middle. We set "previous" too, or the ball would be
      // drawn sliding there from the edge.
      b.transform.position = {};
      b.previous = b.transform;

      // Whoever lost the point gets the next ball.
      Serve(player_scored ? 1.0f : -1.0f);

      // The game is over, so go back to the title, with a new message.
      if (player_score_ == kWinningScore) {
        ChangeTo(MakeTitle("YOU WIN!"));
      }
      if (computer_score_ == kWinningScore) {
        ChangeTo(MakeTitle("COMPUTER WINS"));
      }
    }
  }

  // Draws the score, at the top of the screen.
  void DrawOverlay(Renderer& r) override {
    DrawCentered(
        r, 30,
        std::to_string(player_score_) + "   " + std::to_string(computer_score_),
        6);
  }

 private:
  // Plays a sound at half volume, if it could be loaded. Like the other
  // helpers below, it is only used inside this class.
  static void Play(Services& services, const std::string& file) {
    if (const Sound* sound = services.assets.GetSound(file)) {
      services.audio.Play(*sound, 0.5f);
    }
  }

  // Moves a paddle up (or down, if `amount` is negative), and keeps it inside
  // the court.
  //
  // "float& y" is a reference, so changing y changes the real position. The 1
  // is half the paddle's height.
  static void MovePaddle(Entity& paddle, float amount) {
    float& y = paddle.transform.position.y;
    y = std::clamp(y + amount, -kHalfHeight + 1, kHalfHeight - 1);
  }

  // Bounces the ball off a paddle, if they touch.
  void HitPaddle(Services& services, Entity& b, const Entity& paddle) {
    const auto push = Separation(BoxOf(b), BoxOf(paddle));

    // Only bounce if the ball is moving towards the paddle. Otherwise it
    // could bounce again on its way out, and get stuck inside.
    const bool approaching =
        velocity_.x * (paddle.transform.position.x - b.transform.position.x) >
        0;
    if (!push || !approaching) {
      return;
    }

    // Push the ball out, so that they no longer overlap.
    b.transform.position += *push;

    // Zero in the middle of the paddle, positive near the top, and negative
    // near the bottom. This is what lets a player aim.
    //
    // The further from the paddle's middle it hits, the steeper it leaves.
    const float offset = b.transform.position.y - paddle.transform.position.y;
    const float speed =
        Length(velocity_) * 1.05f;  // each hit is a little faster

    // Turn the ball round: if it was going right, it now goes left.
    const float direction = velocity_.x > 0 ? -1.0f : 1.0f;

    // First choose the direction, and then the speed. std::min stops the
    // ball from ever going faster than 18. At a very high speed, it could
    // jump over a paddle between one step and the next.
    velocity_ = Normalize({direction, offset * 0.8f}) * std::min(speed, 18.0f);
    Play(services, "bounce.wav");
  }

  // Puts the ball in the middle, and sends it to the right (1) or the left
  // (-1). It goes slightly upwards, so that it does not travel in a dull
  // straight line.
  void Serve(float direction) {
    velocity_ = Normalize({direction, 0.35f}) * kBallSpeed;
    serve_delay_ = 0.8f;
  }

  // What the scene remembers from one step to the next.
  EntityId player_ = 0, computer_ = 0, ball_ = 0;
  Vec2 velocity_;
  float serve_delay_ = 0;
  int player_score_ = 0, computer_score_ = 0;
};

// Shows a message, and waits for the player to start. It is much simpler than
// PlayScene: it has no entities, only text.
class TitleScene : public Scene {
 public:
  // Keeps the message, to show it later.
  //
  // std::move(m) means: "I have finished with m, so take the text out of it,
  // and do not copy it". It is only a small saving, and "message(m)" would
  // work too. In other places std::move is required. BodyHandle, in
  // engine/world/entity.h, explains the whole idea.
  explicit TitleScene(std::string m) : message_(std::move(m)) {
    set_background({18, 22, 34, 255});
  }

  void Update(Services& services, float) override {
    // make_unique creates the new scene, and ChangeTo() hands it to the
    // engine.
    //
    // There is no std::move here, because the new scene has no name yet.
    // Nobody else could be using it, so C++ moves it by itself.
    if (services.input.Pressed("confirm")) {
      ChangeTo(std::make_unique<PlayScene>());
    }
  }
  void DrawOverlay(Renderer& r) override {
    DrawCentered(r, 220, message_, 10);
    DrawCentered(r, 380, "Press Space to play", 3);
    DrawCentered(r, 430, "Move with W and S, or the arrow keys", 2);
  }

 private:
  std::string message_;
};

// This is the function that we promised near the top.
std::unique_ptr<Scene> MakeTitle(const std::string& message) {
  return std::make_unique<TitleScene>(message);
}

}  // namespace

// This is outside the namespace without a name, so other files can use it.
std::unique_ptr<Scene> MakePong() { return MakeTitle("PONG"); }

}  // namespace pong
