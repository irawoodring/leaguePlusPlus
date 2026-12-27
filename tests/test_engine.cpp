// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/test_engine.cpp
//
// Checks the main loop, the scenes, and the input.
//
// These tests start the whole engine, but without a window.

#include "check.hpp"
#include "core/engine.hpp"
#include "services/audio.hpp"

using eng::Camera;
using eng::Config;
using eng::Engine;
using eng::Entity;
using eng::EntityId;
using eng::Scene;
using eng::Services;
using eng::Sound;
using eng::Sprite;
using eng::Vec2;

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

// Press F2, and the game must stand still. Press it again, and it goes on.
TEST(engine, pausing_stops_the_game) {
    Engine engine(headless());
    engine.start(std::make_unique<CountingScene>());
    auto& scene = static_cast<CountingScene&>(engine.currentScene());

    // Presses a key, takes one step, and lets go again.
    const auto press = [&](const std::string& action) {
        engine.getInput().simulate(action, true);
        engine.step();
        engine.getInput().simulate(action, false);
    };
    engine.step();
    CHECK(scene.updates == 1);

    press("debug_pause");
    for (int i = 0; i < 10; ++i) engine.step();
    CHECK(scene.updates == 1);

    // Drawing must work during a pause too, with the message on top.
    engine.draw(0.5f);

    // This jump is pressed during the pause, and then the game goes on. By then
    // it is old, so it must not count.
    press("jump");
    press("debug_pause");
    engine.step();
    CHECK(scene.updates == 3);
    CHECK(scene.jumps == 0);
}

// F3 moves the game by exactly one step, however long we wait afterwards.
TEST(engine, a_paused_game_can_take_single_steps) {
    Engine engine(headless());
    engine.start(std::make_unique<CountingScene>());
    auto& scene = static_cast<CountingScene&>(engine.currentScene());

    // The game is still running, so this one also pauses it.
    for (int expected = 1; expected <= 3; ++expected) {
        engine.getInput().simulate("debug_step", true);
        for (int i = 0; i < 5; ++i) engine.step();
        engine.getInput().simulate("debug_step", false);
        CHECK(scene.updates == expected);
    }

    // A jump that is pressed during the pause waits for the next step, and is
    // seen only once.
    engine.getInput().simulate("jump", true);
    for (int i = 0; i < 5; ++i) engine.step();
    CHECK(scene.jumps == 0);
    for (int i = 0; i < 2; ++i) {
        engine.getInput().simulate("debug_step", true);
        engine.step();
        engine.getInput().simulate("debug_step", false);
    }
    CHECK(scene.jumps == 1);
}

// Nothing may slide while the game is paused. Drawing blends the last position
// with the current one, so during a pause the two must be the same.
TEST(engine, a_paused_picture_stands_still) {
    // A scene with one thing in it, which moves in every step.
    struct Moving : Scene {
        void start(Services&) override {
            Entity e;
            e.tag = "mover";
            world.spawn(std::move(e));
        }
        void update(Services&, float) override {
            world.findTag("mover")->transform.position.x += 1;
            world.camera.center.x += 1;
        }
    };
    Engine engine(headless());
    engine.start(std::make_unique<Moving>());
    engine.getInput().simulate("debug_step", true);
    engine.step();
    engine.step();

    auto& world = engine.currentScene().world;
    const Entity& e = *world.findTag("mover");
    CHECK(e.transform.position.x == 1);
    CHECK(e.previous.position.x == e.transform.position.x);
    CHECK(world.camera.previousCenter.x == world.camera.center.x);
}

// The middle of the picture is wherever the camera looks. Up is +y in the
// world, but towards 0 on the screen.
TEST(engine, the_camera_converts_between_pixels_and_metres) {
    Camera camera;
    camera.screenSize = {1280, 720};
    camera.center = {5, 3};
    camera.pixelsPerUnit = 64;

    const Vec2 middle = camera.toWorld({640, 360});
    CHECK_NEAR(middle.x, 5, 0.001f);
    CHECK_NEAR(middle.y, 3, 0.001f);

    // One metre to the right, and one metre up.
    const Vec2 corner = camera.toWorld({704, 296});
    CHECK_NEAR(corner.x, 6, 0.001f);
    CHECK_NEAR(corner.y, 4, 0.001f);

    // There and back again.
    const Vec2 back = camera.toScreen(camera.toWorld({100, 200}));
    CHECK_NEAR(back.x, 100, 0.01f);
    CHECK_NEAR(back.y, 200, 0.01f);
}

// The engine tells the camera how large the picture is. Our test picture has
// 320 by 180 pixels, so its middle is at (160, 90).
TEST(engine, the_mouse_points_at_a_place_in_the_world) {
    Engine engine(headless());
    engine.start(std::make_unique<CountingScene>());
    engine.getInput().simulateMouse({160, 90});

    const Camera& camera = engine.currentScene().world.camera;
    const Vec2 target = camera.toWorld(engine.getInput().mouse());
    CHECK_NEAR(target.x, camera.center.x, 0.001f);
    CHECK_NEAR(target.y, camera.center.y, 0.001f);
}

// Two boxes in the same place, one in front of the other, and one that is
// turned. Click them, and see which one is chosen.
TEST(engine, a_click_during_a_pause_inspects_an_entity) {
    struct Boxes : Scene {
        EntityId back = 0, front = 0, turned = 0;
        int clicks = 0;
        void start(Services&) override {
            // The one in front is spawned first, so only its layer puts it on
            // top.
            front = spawnBox("front", {0, 0}, {1, 1}, 5, 0);
            back = spawnBox("back", {0, 0}, {2, 2}, 0, 0);

            // A long plank, standing on its end. 1.5708 is a quarter turn.
            turned = spawnBox("turned", {2, 0}, {2, 0.4f}, 0, 1.5708f);
        }
        EntityId spawnBox(const std::string& tag, Vec2 position, Vec2 size, int layer, float rotation) {
            Entity e;
            e.tag = tag;
            e.transform = {position, rotation};
            e.sprite = Sprite{};
            e.sprite->size = size;
            e.sprite->layer = layer;
            return world.spawn(std::move(e));
        }
        void update(Services& services, float) override {
            if (services.input.pressed("click")) ++clicks;
        }
        std::vector<std::string> describe(EntityId id) override {
            if (id == front) return {"health: 3"};
            return {};
        }
    };
    Engine engine(headless());
    engine.start(std::make_unique<Boxes>());
    auto& scene = static_cast<Boxes&>(engine.currentScene());

    // Clicks a place in the world, as a real mouse button would. That sets off
    // two actions: one for the game, and one for the inspector.
    const auto click = [&](Vec2 place) {
        engine.getInput().simulateMouse(scene.world.camera.toScreen(place));
        for (const char* action : {"click", "debug_select"}) engine.getInput().simulate(action, true);
        engine.step();
        for (const char* action : {"click", "debug_select"}) engine.getInput().simulate(action, false);
        return engine.getInspector().selection();
    };

    // While the game is running, a click belongs to the game.
    CHECK(click({0, 0}) == 0);
    CHECK(scene.clicks == 1);

    // During a pause, it belongs to the inspector.
    engine.getInput().simulate("debug_pause", true);
    engine.step();
    CHECK(click({0, 0}) == scene.front);
    CHECK(click({0.8f, 0}) == scene.back);

    // This is inside the plank only because the plank is turned.
    CHECK(click({2, 0.9f}) == scene.turned);
    CHECK(click({2.9f, 0}) == 0);

    // The scene can add its own lines, at the end.
    click({0, 0});
    const auto lines = engine.getInspector().describe(scene);
    CHECK(lines.at(1) == "tag: \"front\"");
    CHECK(lines.back() == "health: 3");
    engine.draw(1);

    // Destroy it while it is chosen. The inspector must survive that.
    scene.world.destroy(scene.front);
    CHECK(engine.getInspector().describe(scene).size() == 1);
    engine.draw(1);

    // The clicks during the pause must never reach the game.
    engine.getInput().simulate("debug_step", true);
    engine.step();
    CHECK(scene.clicks == 1);
}

// We cannot listen to the music here, but we can ask what is playing.
TEST(engine, music_plays_until_it_is_stopped) {
    struct Musical : Scene {
        void start(Services& s) override {
            const Sound* tune = s.assets.sound("music.wav");
            const Sound* other = s.assets.sound("win.wav");
            CHECK(tune != nullptr);
            CHECK(other != nullptr);
            if (!tune || !other) return;

            // Nothing plays until we ask for it.
            CHECK(s.audio.currentMusic() == nullptr);
            s.audio.playMusic(*tune);
            CHECK(s.audio.currentMusic() == tune);

            // Asking again is fine, and so is a sound effect at the same time.
            s.audio.playMusic(*tune, 0.5f);
            s.audio.play(*other);
            CHECK(s.audio.currentMusic() == tune);

            // Another piece takes its place.
            s.audio.playMusic(*other);
            CHECK(s.audio.currentMusic() == other);

            // Stopping twice must do no harm.
            s.audio.stopMusic();
            s.audio.stopMusic();
            CHECK(s.audio.currentMusic() == nullptr);

            // Leave some music on, so that the engine has to deal with it while
            // it runs, and when it shuts down.
            s.audio.playMusic(*other);
        }
    };
    Config config = headless();
    config.assetFolder = std::string(PLATFORMER_FOLDER) + "/assets";
    config.maxSteps = 30;
    Engine engine(config);
    engine.start(std::make_unique<Musical>());
    engine.run();
}

// A game uses the left mouse button for shooting. During a pause, that button
// belongs to the inspector, and must not fire a shot in the next step.
TEST(engine, inspecting_does_not_set_off_other_actions) {
    eng::Input input;
    CHECK(input.bind("shoot", {"X", "Mouse Left"}));
    for (const char* action : {"shoot", "click", "debug_select", "jump"}) input.simulate(action, true);
    input.forgetKeysOf("debug_select");
    CHECK(!input.pressed("shoot"));
    CHECK(!input.pressed("click"));
    CHECK(!input.pressed("debug_select"));

    // Space has nothing to do with the mouse, so the jump is still there.
    CHECK(input.pressed("jump"));

    // An action that nobody has set up has no keys, and that is fine.
    input.forgetKeysOf("dance");

    // A spelling mistake is reported.
    CHECK(!input.bind("shoot", {"Mouse Lefft"}));
}

// F4 works in every game, and even during a pause.
TEST(engine, sound_can_be_switched_off) {
    // A scene that keeps an eye on the loudspeaker.
    struct Listener : Scene {
        const eng::Audio* audio = nullptr;
        void start(Services& s) override { audio = &s.audio; }
    };
    Engine engine(headless());
    engine.start(std::make_unique<Listener>());
    const eng::Audio& audio = *static_cast<Listener&>(engine.currentScene()).audio;
    const auto press = [&](const std::string& action) {
        engine.getInput().simulate(action, true);
        engine.step();
        engine.getInput().simulate(action, false);
    };
    CHECK(!audio.isMuted());
    press("mute");
    CHECK(audio.isMuted());

    // Draw the reminder on the screen.
    engine.draw(1);
    press("debug_pause");
    press("mute");
    CHECK(!audio.isMuted());
}
