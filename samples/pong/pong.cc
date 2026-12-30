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
// A good way to read it: start with PlayScene::start(), which sets up the
// court, and go on to PlayScene::update(), which holds the rules. Then try
// changing the numbers just below!
//
// Pong: the week 6 milestone. It uses the World, Scene, Input and Renderer, and
// a hand-written collision test. There is no Box2D and no Lua here.

#include "pong.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "services/assets.h"
#include "services/audio.h"
#include "services/input.h"

// These are USING-DECLARATIONS. Each lets us write one name without its
// surname: Vec2 instead of league::Vec2. The list also shows a reader exactly what
// this file takes from the engine.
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
using league::Renderer;
using league::Scene;
using league::Services;
using league::Sound;
using league::Sprite;
using league::Vec2;
using league::length;
using league::normalize;
using league::separation;

// A namespace without a name keeps everything inside it private to this file.
namespace pong {
namespace {

// The middle of the court is (0, 0). So the left edge is at x = -10, and the
// right edge is at x = 10. Speeds are in metres per second.
constexpr float halfWidth = 10;  // the court, in metres
constexpr float halfHeight = 5.6f;
constexpr float paddleSpeed = 9;
constexpr float ballSpeed = 9;

// The first to reach this many points wins.
constexpr int winningScore = 5;

// Returns a title screen that shows this message.
//
// The two scenes each need to create the other, but one of them has to come
// first in the file. This line promises that makeTitle() exists further down.
std::unique_ptr<Scene> makeTitle(const std::string& message);

// Draws text in the middle of the screen, `y` pixels from the top. Half of the
// space that is left over goes to the left of the text.
void drawCentered(Renderer& r, float y, const std::string& text, float scale) {
    r.drawText({(r.screen_size().x - Renderer::textWidth(text, scale)) / 2, y}, text, scale);
}

// Returns a coloured block. Everything in Pong is one: the paddles, the ball
// and the net. Position and size are in metres.
Entity makeBlock(Vec2 position, Vec2 size, Color color) {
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
Box boxOf(const Entity& e) { return {e.transform.position, e.sprite->size * 0.5f}; }

// The game itself. When somebody wins, it changes back to a TitleScene.
class PlayScene : public Scene {
public:
    // Sets up the court. This runs once, at the start of each game.
    void start(Services&) override {
        set_background({18, 22, 34, 255});

        // The net is eleven short blocks, one above the other.
        for (int i = -5; i <= 5; ++i)
            world().spawn(makeBlock({0, static_cast<float>(i)}, {0.08f, 0.5f}, {70, 80, 110, 255}));

        // The player is on the left, in blue, and the computer on the right, in
        // orange.
        //
        // Keep the ids of the things that we need to find again later.
        player = world().spawn(makeBlock({-9, 0}, {0.35f, 2}, {110, 200, 255, 255}));
        computer = world().spawn(makeBlock({9, 0}, {0.35f, 2}, {255, 150, 110, 255}));
        ball = world().spawn(makeBlock({0, 0}, {0.35f, 0.35f}, {255, 255, 255, 255}));

        // The first ball goes to the right, towards the computer.
        serve(1);
    }

    // Applies the rules. This runs 60 times a second.
    void update(Services& services, float dt) override {
        // Look up the three things that move.
        //
        // Safe to hold for this function only: nothing here spawns or destroys.
        Entity& p = *world().find(player);
        Entity& c = *world().find(computer);
        Entity& b = *world().find(ball);

        // Distance is speed multiplied by time. axis() is -1, 0 or 1, for down,
        // still or up. So this moves the paddle the right way, or not at all.
        movePaddle(p, services.input.axis("vertical") * paddleSpeed * dt);

        // How far does the computer have to go? And how far can it go in one
        // step?
        //
        // The computer follows the ball, but is slower than the player.
        const float distance = b.transform.position.y - c.transform.position.y;

        // At 0.6 of the player's speed, it can be beaten. Try 0.9 for a real
        // challenge, or 0.3 for an easy win.
        const float reach = paddleSpeed * 0.6f * dt;

        // std::clamp keeps a number between two limits. So the paddle goes
        // straight to the ball if it is close, and otherwise as far as it can.
        movePaddle(c, std::clamp(distance, -reach, reach));

        // Before each serve there is a short pause, so that everyone is ready.
        if (serveDelay > 0) {
            serveDelay -= dt;
            return;
        }

        // Move the ball. This is why Vec2 has its own + and *.
        b.transform.position += velocity * dt;

        // y * velocity.y is positive when both have the same sign: above the
        // middle and going up, or below it and going down. That means it is
        // moving outwards.
        //
        // Walls: turn back only if moving outwards, or the ball could get
        // stuck.
        const float y = b.transform.position.y;
        if (std::abs(y) > halfHeight - 0.2f && y * velocity.y > 0) {
            velocity.y = -velocity.y;
            play(services, "bounce.wav");
        }

        // Check the ball against both paddles.
        for (const Entity* paddle : {&p, &c}) hitPaddle(services, b, *paddle);

        // The ball has left the court, so somebody has scored.
        if (std::abs(b.transform.position.x) > halfWidth) {
            const bool playerScored = b.transform.position.x > 0;

            // Choose one of the two scores, and add one to it.
            ++(playerScored ? playerScore : computerScore);

            // Let the players hear it as well as see it.
            play(services, "score.wav");

            // Back to the middle. We set "previous" too, or the ball would be
            // drawn sliding there from the edge.
            b.transform.position = {};
            b.previous = b.transform;

            // Whoever lost the point gets the next ball.
            serve(playerScored ? 1.0f : -1.0f);

            // The game is over, so go back to the title, with a new message.
            if (playerScore == winningScore) changeTo(makeTitle("YOU WIN!"));
            if (computerScore == winningScore) changeTo(makeTitle("COMPUTER WINS"));
        }
    }

    // Draws the score, at the top of the screen.
    void drawOverlay(Renderer& r) override {
        drawCentered(r, 30, std::to_string(playerScore) + "   " + std::to_string(computerScore), 6);
    }

private:
    // Plays a sound at half volume, if it could be loaded. Like the other
    // helpers below, it is only used inside this class.
    static void play(Services& services, const std::string& file) {
        if (const Sound* sound = services.assets.GetSound(file)) services.audio.play(*sound, 0.5f);
    }

    // Moves a paddle up (or down, if `amount` is negative), and keeps it inside
    // the court.
    //
    // "float& y" is a reference, so changing y changes the real position. The 1
    // is half the paddle's height.
    static void movePaddle(Entity& paddle, float amount) {
        float& y = paddle.transform.position.y;
        y = std::clamp(y + amount, -halfHeight + 1, halfHeight - 1);
    }

    // Bounces the ball off a paddle, if they touch.
    void hitPaddle(Services& services, Entity& b, const Entity& paddle) {
        const auto push = separation(boxOf(b), boxOf(paddle));

        // Only bounce if the ball is moving towards the paddle. Otherwise it
        // could bounce again on its way out, and get stuck inside.
        const bool approaching = velocity.x * (paddle.transform.position.x - b.transform.position.x) > 0;
        if (!push || !approaching) return;

        // Push the ball out, so that they no longer overlap.
        b.transform.position += *push;

        // Zero in the middle of the paddle, positive near the top, and negative
        // near the bottom. This is what lets a player aim.
        //
        // The further from the paddle's middle it hits, the steeper it leaves.
        const float offset = b.transform.position.y - paddle.transform.position.y;
        const float speed = length(velocity) * 1.05f;  // each hit is a little faster

        // Turn the ball round: if it was going right, it now goes left.
        const float direction = velocity.x > 0 ? -1.0f : 1.0f;

        // First choose the direction, and then the speed. std::min stops the
        // ball from ever going faster than 18. At a very high speed, it could
        // jump over a paddle between one step and the next.
        velocity = normalize({direction, offset * 0.8f}) * std::min(speed, 18.0f);
        play(services, "bounce.wav");
    }

    // Puts the ball in the middle, and sends it to the right (1) or the left
    // (-1). It goes slightly upwards, so that it does not travel in a dull
    // straight line.
    void serve(float direction) {
        velocity = normalize({direction, 0.35f}) * ballSpeed;
        serveDelay = 0.8f;
    }

    // What the scene remembers from one step to the next.
    EntityId player = 0, computer = 0, ball = 0;
    Vec2 velocity;
    float serveDelay = 0;
    int playerScore = 0, computerScore = 0;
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
    explicit TitleScene(std::string m) : message(std::move(m)) { set_background({18, 22, 34, 255}); }

    void update(Services& services, float) override {
        // make_unique creates the new scene, and changeTo() hands it to the
        // engine.
        //
        // There is no std::move here, because the new scene has no name yet.
        // Nobody else could be using it, so C++ moves it by itself.
        if (services.input.pressed("confirm")) changeTo(std::make_unique<PlayScene>());
    }
    void drawOverlay(Renderer& r) override {
        drawCentered(r, 220, message, 10);
        drawCentered(r, 380, "Press Space to play", 3);
        drawCentered(r, 430, "Move with W and S, or the arrow keys", 2);
    }

private:
    std::string message;
};

// This is the function that we promised near the top.
std::unique_ptr<Scene> makeTitle(const std::string& message) {
    return std::make_unique<TitleScene>(message);
}

}  // namespace

// This is outside the namespace without a name, so other files can use it.
std::unique_ptr<Scene> makePong() { return makeTitle("PONG"); }

}  // namespace pong
