// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/test_engine.cpp
//
// Checks the main loop, the scenes, and the input.
//
// These tests start the whole engine, but without a window.

#include "check.hpp"
#include "core/engine.hpp"

using eng::Config;
using eng::Engine;
using eng::Entity;
using eng::Scene;
using eng::Services;
using eng::Sprite;

namespace {

// Returns settings for an engine that nobody will look at.
Config headless() {
    // All the other settings keep their usual values.
    Config c;
    c.headless = true;

    // A small picture, because that is quicker to draw.
    c.width = 320;
    c.height = 180;
    return c;
}

// A scene that only counts how often things happen. A small stand-in like this
// is often the easiest way to test something.
class CountingScene : public Scene {
public:
    explicit CountingScene(bool leave = false) : leaveAfterOne(leave) {}
    void update(Services& services, float) override {
        // Count every call, and every new press of the jump key.
        ++updates;
        if (services.input.pressed("jump")) ++jumps;

        // If it was asked to, it swaps itself for a new scene in its first
        // step.
        if (leaveAfterOne) changeTo(std::make_unique<CountingScene>());
    }
    int updates = 0, jumps = 0;

private:
    bool leaveAfterOne;
};

}  // namespace

// Ask for ten steps, and count them.
TEST(engine, runs_the_requested_number_of_steps) {
    // Take the usual test settings, and change one of them.
    Config config = headless();
    config.maxSteps = 10;
    Engine engine(config);

    // The scene now belongs to the engine. We can still look at it, by asking
    // for currentScene().
    engine.start(std::make_unique<CountingScene>());

    // This returns by itself, because of maxSteps.
    engine.run();

    // We only have a Scene here, but we know which kind it really is.
    // static_cast tells the compiler. Be careful with it: if we were wrong, it
    // would not notice.
    CHECK(static_cast<CountingScene&>(engine.currentScene()).updates == 10);
}

// Hold down a key for five steps. That must be one jump, and not five.
TEST(engine, a_key_press_is_seen_by_one_step_only) {
    // Every test makes an engine of its own. So no test can be upset by what
    // another one has left behind.
    Engine engine(headless());
    engine.start(std::make_unique<CountingScene>());

    // Pretend that somebody presses the key, and keeps holding it.
    engine.getInput().simulate("jump", true);
    for (int i = 0; i < 5; ++i) engine.step();
    CHECK(static_cast<CountingScene&>(engine.currentScene()).jumps == 1);

    // But it still counts as being held.
    CHECK(engine.getInput().down("jump"));
}

// After one step, there should be a different scene.
TEST(engine, a_scene_can_replace_itself) {
    Engine engine(headless());

    // "true" means: leave after your first step.
    engine.start(std::make_unique<CountingScene>(true));

    // Remember the address of the first scene. We only compare it later, and
    // never use it, because by then that scene has been deleted.
    const Scene* first = &engine.currentScene();
    engine.step();

    // Two objects that exist at the same time never have the same address. The
    // new scene was made before the old one was deleted, so this is a fair
    // test.
    CHECK(&engine.currentScene() != first);
    engine.step();

    // The new scene has had one update since then.
    CHECK(static_cast<CountingScene&>(engine.currentScene()).updates == 1);
}

// Ask for files that do not exist. We should get a stand-in picture, no sound,
// and no crash. You will see error messages in the log, as you should.
TEST(engine, missing_files_do_not_stop_the_game) {
    Engine engine(headless());

    // A class can be written right inside a function, if nobody else needs it.
    struct Missing : Scene {
        void start(Services& s) override {
            // Try to show something with the missing picture.
            Entity e;
            e.sprite = Sprite{};
            e.sprite->texture = s.assets.texture("nothing.png");
            CHECK(e.sprite->texture != nullptr);  // the checkerboard
            CHECK(s.assets.sound("nothing.wav") == nullptr);

            // Hand it over. From here on, "e" is empty, and must not be used.
            world.spawn(std::move(e));
        }
    };

    // If anything in here crashed, the whole test program would stop, and CTest
    // would report it.
    engine.start(std::make_unique<Missing>());
    engine.step();

    // Drawing the stand-in picture must work too.
    engine.draw(0.5f);
}
