// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: samples/starter/main.cpp
//
// An almost empty game, to copy when you begin one of your own.
//
// It shows a blue square that you can move with the arrow keys or WASD. That is
// all, and the rest is up to you.
//
// HOW TO MAKE IT YOURS
// 1. Copy the folder samples/starter, and give the copy your game's name.
// 2. In CMakeLists.txt, copy the lines about "starter", and change the name in
//    all of them.
// 3. Change the comment at the top of this file, so that it describes your
//    game.
//
// THINGS TO TRY FIRST
// - Change the colour and the size of the player.
// - Let the player follow the mouse. See Input::mouse(), in input.hpp.
// - Stop the player from leaving the screen. movePaddle(), in Pong, does it.
// - Spawn a second square, and use separation() from math/shapes.hpp to notice
//   when the two touch.
//
// For a game written in Lua, begin with a copy of samples/starter_lua instead.

#include <memory>
#include <string>
#include <utility>

#include "core/engine.hpp"

// The names that we use from the engine. See pong.cpp for an explanation.
using eng::Config;
using eng::Entity;
using eng::EntityId;
using eng::Renderer;
using eng::Scene;
using eng::Services;
using eng::Sprite;
using eng::Vec2;
using eng::runGame;

// A namespace without a name keeps everything inside it private to this file.
namespace {

// In metres per second. The screen is 20 metres wide.
constexpr float playerSpeed = 6;

// The whole game. If yours has several screens, make a Scene for each of them.
class GameScene : public Scene {
public:
    // Sets up the game. This runs once.
    void start(Services&) override {
        // Red, green, blue and alpha, each from 0 to 255.
        background = {30, 34, 48, 255};

        // An entity with a Sprite but no picture is drawn as a plain box.
        Entity square;
        square.tag = "player";
        square.sprite = Sprite{};
        square.sprite->size = {1, 1};
        square.sprite->tint = {110, 200, 255, 255};

        // Hand it over to the world, and keep its id, to find it again later.
        player = world.spawn(std::move(square));
    }

    // Applies the rules. This runs 60 times a second, and dt is 1/60.
    void update(Services& services, float dt) override {
        // Each of these is -1, 0 or 1.
        const Vec2 direction{services.input.axis("horizontal"), services.input.axis("vertical")};

        // find() returns null if the entity has been destroyed, so always ask.
        if (Entity* p = world.find(player)) p->transform.position += direction * playerSpeed * dt;
    }

    // Draws text on top of the game. Positions are in pixels, from the top
    // left.
    void drawOverlay(Renderer& r) override {
        r.drawText({20, 20}, "Move with the arrow keys or WASD", 2);
    }

private:
    // What the scene remembers from one step to the next.
    EntityId player = 0;
};

// Returns the first scene. The engine calls this when it is ready.
std::unique_ptr<Scene> makeFirstScene() { return std::make_unique<GameScene>(); }

}  // namespace

int main(int argc, char** argv) {
    Config config;
    config.title = "My game";

    // Put your pictures and sounds in a folder called "assets", beside this
    // file. GAME_FOLDER comes from CMakeLists.txt.
    config.assetFolder = std::string(GAME_FOLDER) + "/assets";
    return runGame(config, makeFirstScene, argc, argv);
}
