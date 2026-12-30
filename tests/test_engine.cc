// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/test_engine.cc
//
// Checks the main loop, the scenes, and the input.
//
// These tests start the whole engine, but without a window.

#include "check.h"
#include "core/engine.h"
#include "services/audio.h"

using league::Camera;
using league::Config;
using league::Engine;
using league::Entity;
using league::EntityId;
using league::Scene;
using league::Services;
using league::Sound;
using league::Sprite;
using league::Vec2;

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
        ++updates_;
        if (services.input.pressed("jump")) ++jumps_;

        // If it was asked to, it swaps itself for a new scene in its first
        // step.
        if (leaveAfterOne) changeTo(std::make_unique<CountingScene>());
    }
    int updates() const { return updates_; }
    int jumps() const { return jumps_; }

private:
    int updates_ = 0;
    int jumps_ = 0;
    bool leaveAfterOne;
};

}  // namespace

// Ask for ten steps, and count them.
LEAGUE_TEST(Engine, RunsTheRequestedNumberOfSteps) {
    // Take the usual test settings, and change one of them.
    Config config = headless();
    config.maxSteps = 10;
    Engine engine(config);

    // The scene now belongs to the engine. We can still look at it, by asking
    // for current_scene().
    engine.start(std::make_unique<CountingScene>());

    // This returns by itself, because of maxSteps.
    engine.run();

    // We only have a Scene here, but we know which kind it really is.
    // static_cast tells the compiler. Be careful with it: if we were wrong, it
    // would not notice.
    LEAGUE_CHECK(static_cast<CountingScene&>(engine.current_scene()).updates() == 10);
}

// Hold down a key for five steps. That must be one jump, and not five.
LEAGUE_TEST(Engine, AKeyPressIsSeenByOneStepOnly) {
    // Every test makes an engine of its own. So no test can be upset by what
    // another one has left behind.
    Engine engine(headless());
    engine.start(std::make_unique<CountingScene>());

    // Pretend that somebody presses the key, and keeps holding it.
    engine.input().simulate("jump", true);
    for (int i = 0; i < 5; ++i) engine.step();
    LEAGUE_CHECK(static_cast<CountingScene&>(engine.current_scene()).jumps() == 1);

    // But it still counts as being held.
    LEAGUE_CHECK(engine.input().down("jump"));
}

// After one step, there should be a different scene.
LEAGUE_TEST(Engine, ASceneCanReplaceItself) {
    Engine engine(headless());

    // "true" means: leave after your first step.
    engine.start(std::make_unique<CountingScene>(true));

    // Remember the address of the first scene. We only compare it later, and
    // never use it, because by then that scene has been deleted.
    const Scene* first = &engine.current_scene();
    engine.step();

    // Two objects that exist at the same time never have the same address. The
    // new scene was made before the old one was deleted, so this is a fair
    // test.
    LEAGUE_CHECK(&engine.current_scene() != first);
    engine.step();

    // The new scene has had one update since then.
    LEAGUE_CHECK(static_cast<CountingScene&>(engine.current_scene()).updates() == 1);
}

// Ask for files that do not exist. We should get a stand-in picture, no sound,
// and no crash. You will see error messages in the log, as you should.
LEAGUE_TEST(Engine, MissingFilesDoNotStopTheGame) {
    Engine engine(headless());

    // A class can be written right inside a function, if nobody else needs it.
    class Missing : public Scene {
    public:
        void start(Services& s) override {
            // Try to show something with the missing picture.
            Entity e;
            e.sprite = Sprite{};
            e.sprite->texture = s.assets.GetTexture("nothing.png");
            LEAGUE_CHECK(e.sprite->texture != nullptr);  // the checkerboard
            LEAGUE_CHECK(s.assets.GetSound("nothing.wav") == nullptr);

            // Hand it over. From here on, "e" is empty, and must not be used.
            world().spawn(std::move(e));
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
LEAGUE_TEST(Engine, PausingStopsTheGame) {
    Engine engine(headless());
    engine.start(std::make_unique<CountingScene>());
    auto& scene = static_cast<CountingScene&>(engine.current_scene());

    // Presses a key, takes one step, and lets go again.
    const auto press = [&](const std::string& action) {
        engine.input().simulate(action, true);
        engine.step();
        engine.input().simulate(action, false);
    };
    engine.step();
    LEAGUE_CHECK(scene.updates() == 1);

    press("debug_pause");
    for (int i = 0; i < 10; ++i) engine.step();
    LEAGUE_CHECK(scene.updates() == 1);

    // Drawing must work during a pause too, with the message on top.
    engine.draw(0.5f);

    // This jump is pressed during the pause, and then the game goes on. By then
    // it is old, so it must not count.
    press("jump");
    press("debug_pause");
    engine.step();
    LEAGUE_CHECK(scene.updates() == 3);
    LEAGUE_CHECK(scene.jumps() == 0);
}

// F3 moves the game by exactly one step, however long we wait afterwards.
LEAGUE_TEST(Engine, APausedGameCanTakeSingleSteps) {
    Engine engine(headless());
    engine.start(std::make_unique<CountingScene>());
    auto& scene = static_cast<CountingScene&>(engine.current_scene());

    // The game is still running, so this one also pauses it.
    for (int expected = 1; expected <= 3; ++expected) {
        engine.input().simulate("debug_step", true);
        for (int i = 0; i < 5; ++i) engine.step();
        engine.input().simulate("debug_step", false);
        LEAGUE_CHECK(scene.updates() == expected);
    }

    // A jump that is pressed during the pause waits for the next step, and is
    // seen only once.
    engine.input().simulate("jump", true);
    for (int i = 0; i < 5; ++i) engine.step();
    LEAGUE_CHECK(scene.jumps() == 0);
    for (int i = 0; i < 2; ++i) {
        engine.input().simulate("debug_step", true);
        engine.step();
        engine.input().simulate("debug_step", false);
    }
    LEAGUE_CHECK(scene.jumps() == 1);
}

// Nothing may slide while the game is paused. Drawing blends the last position
// with the current one, so during a pause the two must be the same.
LEAGUE_TEST(Engine, APausedPictureStandsStill) {
    // A scene with one thing in it, which moves in every step.
    class Moving : public Scene {
    public:
        void start(Services&) override {
            Entity e;
            e.tag = "mover";
            world().spawn(std::move(e));
        }
        void update(Services&, float) override {
            world().findTag("mover")->transform.position.x += 1;
            world().camera().center.x += 1;
        }
    };
    Engine engine(headless());
    engine.start(std::make_unique<Moving>());
    engine.input().simulate("debug_step", true);
    engine.step();
    engine.step();

    league::World& world = engine.current_scene().world();
    const Entity& e = *world.findTag("mover");
    LEAGUE_CHECK(e.transform.position.x == 1);
    LEAGUE_CHECK(e.previous.position.x == e.transform.position.x);
    LEAGUE_CHECK(world.camera().previousCenter.x == world.camera().center.x);
}

// The middle of the picture is wherever the camera looks. Up is +y in the
// world, but towards 0 on the screen.
LEAGUE_TEST(Engine, TheCameraConvertsBetweenPixelsAndMetres) {
    Camera camera;
    camera.screenSize = {1280, 720};
    camera.center = {5, 3};
    camera.pixelsPerUnit = 64;

    const Vec2 middle = camera.toWorld({640, 360});
    LEAGUE_CHECK_NEAR(middle.x, 5, 0.001f);
    LEAGUE_CHECK_NEAR(middle.y, 3, 0.001f);

    // One metre to the right, and one metre up.
    const Vec2 corner = camera.toWorld({704, 296});
    LEAGUE_CHECK_NEAR(corner.x, 6, 0.001f);
    LEAGUE_CHECK_NEAR(corner.y, 4, 0.001f);

    // There and back again.
    const Vec2 back = camera.toScreen(camera.toWorld({100, 200}));
    LEAGUE_CHECK_NEAR(back.x, 100, 0.01f);
    LEAGUE_CHECK_NEAR(back.y, 200, 0.01f);
}

// The engine tells the camera how large the picture is. Our test picture has
// 320 by 180 pixels, so its middle is at (160, 90).
LEAGUE_TEST(Engine, TheMousePointsAtAPlaceInTheWorld) {
    Engine engine(headless());
    engine.start(std::make_unique<CountingScene>());
    engine.input().simulateMouse({160, 90});

    const Camera& camera = engine.current_scene().world().camera();
    const Vec2 target = camera.toWorld(engine.input().mouse());
    LEAGUE_CHECK_NEAR(target.x, camera.center.x, 0.001f);
    LEAGUE_CHECK_NEAR(target.y, camera.center.y, 0.001f);
}

// Two boxes in the same place, one in front of the other, and one that is
// turned. Click them, and see which one is chosen.
LEAGUE_TEST(Engine, AClickDuringAPauseInspectsAnEntity) {
    class Boxes : public Scene {
    public:
        EntityId back() const { return back_; }
        EntityId front() const { return front_; }
        EntityId turned() const { return turned_; }
        int clicks() const { return clicks_; }
        void start(Services&) override {
            // The one in front is spawned first, so only its layer puts it on
            // top.
            front_ = spawnBox("front", {0, 0}, {1, 1}, 5, 0);
            back_ = spawnBox("back", {0, 0}, {2, 2}, 0, 0);

            // A long plank, standing on its end. 1.5708 is a quarter turn.
            turned_ = spawnBox("turned", {2, 0}, {2, 0.4f}, 0, 1.5708f);
        }
        EntityId spawnBox(const std::string& tag, Vec2 position, Vec2 size, int layer, float rotation) {
            Entity e;
            e.tag = tag;
            e.transform = {position, rotation};
            e.sprite = Sprite{};
            e.sprite->size = size;
            e.sprite->layer = layer;
            return world().spawn(std::move(e));
        }
        void update(Services& services, float) override {
            if (services.input.pressed("click")) ++clicks_;
        }
        std::vector<std::string> describe(EntityId id) override {
            if (id == front_) return {"health: 3"};
            return {};
        }

    private:
        EntityId back_ = 0;
        EntityId front_ = 0;
        EntityId turned_ = 0;
        int clicks_ = 0;
    };
    Engine engine(headless());
    engine.start(std::make_unique<Boxes>());
    auto& scene = static_cast<Boxes&>(engine.current_scene());

    // Clicks a place in the world, as a real mouse button would. That sets off
    // two actions: one for the game, and one for the inspector.
    const auto click = [&](Vec2 place) {
        engine.input().simulateMouse(scene.world().camera().toScreen(place));
        for (const char* action : {"click", "debug_select"}) engine.input().simulate(action, true);
        engine.step();
        for (const char* action : {"click", "debug_select"}) engine.input().simulate(action, false);
        return engine.inspector().selected();
    };

    // While the game is running, a click belongs to the game.
    LEAGUE_CHECK(click({0, 0}) == 0);
    LEAGUE_CHECK(scene.clicks() == 1);

    // During a pause, it belongs to the inspector.
    engine.input().simulate("debug_pause", true);
    engine.step();
    LEAGUE_CHECK(click({0, 0}) == scene.front());
    LEAGUE_CHECK(click({0.8f, 0}) == scene.back());

    // This is inside the plank only because the plank is turned.
    LEAGUE_CHECK(click({2, 0.9f}) == scene.turned());
    LEAGUE_CHECK(click({2.9f, 0}) == 0);

    // The scene can add its own lines, at the end.
    click({0, 0});
    const auto lines = engine.inspector().describe(scene);
    LEAGUE_CHECK(lines.at(1) == "tag: \"front\"");
    LEAGUE_CHECK(lines.back() == "health: 3");
    engine.draw(1);

    // Destroy it while it is chosen. The inspector must survive that.
    scene.world().destroy(scene.front());
    LEAGUE_CHECK(engine.inspector().describe(scene).size() == 1);
    engine.draw(1);

    // The clicks during the pause must never reach the game.
    engine.input().simulate("debug_step", true);
    engine.step();
    LEAGUE_CHECK(scene.clicks() == 1);
}

// We cannot listen to the music here, but we can ask what is playing.
LEAGUE_TEST(Engine, MusicPlaysUntilItIsStopped) {
    class Musical : public Scene {
    public:
        void start(Services& s) override {
            const Sound* tune = s.assets.GetSound("music.wav");
            const Sound* other = s.assets.GetSound("win.wav");
            LEAGUE_CHECK(tune != nullptr);
            LEAGUE_CHECK(other != nullptr);
            if (!tune || !other) return;

            // Nothing plays until we ask for it.
            LEAGUE_CHECK(s.audio.current_music() == nullptr);
            s.audio.playMusic(*tune);
            LEAGUE_CHECK(s.audio.current_music() == tune);

            // Asking again is fine, and so is a sound effect at the same time.
            s.audio.playMusic(*tune, 0.5f);
            s.audio.play(*other);
            LEAGUE_CHECK(s.audio.current_music() == tune);

            // Another piece takes its place.
            s.audio.playMusic(*other);
            LEAGUE_CHECK(s.audio.current_music() == other);

            // Stopping twice must do no harm.
            s.audio.stopMusic();
            s.audio.stopMusic();
            LEAGUE_CHECK(s.audio.current_music() == nullptr);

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
LEAGUE_TEST(Engine, InspectingDoesNotSetOffOtherActions) {
    league::Input input;
    LEAGUE_CHECK(input.bind("shoot", {"X", "Mouse Left"}));
    for (const char* action : {"shoot", "click", "debug_select", "jump"}) input.simulate(action, true);
    input.forgetKeysOf("debug_select");
    LEAGUE_CHECK(!input.pressed("shoot"));
    LEAGUE_CHECK(!input.pressed("click"));
    LEAGUE_CHECK(!input.pressed("debug_select"));

    // Space has nothing to do with the mouse, so the jump is still there.
    LEAGUE_CHECK(input.pressed("jump"));

    // An action that nobody has set up has no keys, and that is fine.
    input.forgetKeysOf("dance");

    // A spelling mistake is reported.
    LEAGUE_CHECK(!input.bind("shoot", {"Mouse Lefft"}));
}

// F4 works in every game, and even during a pause.
LEAGUE_TEST(Engine, SoundCanBeSwitchedOff) {
    // A scene that keeps an eye on the loudspeaker.
    class Listener : public Scene {
    public:
        void start(Services& s) override { audio_ = &s.audio; }
        const league::Audio& audio() const { return *audio_; }

    private:
        const league::Audio* audio_ = nullptr;
    };
    Engine engine(headless());
    engine.start(std::make_unique<Listener>());
    const league::Audio& audio = static_cast<Listener&>(engine.current_scene()).audio();
    const auto press = [&](const std::string& action) {
        engine.input().simulate(action, true);
        engine.step();
        engine.input().simulate(action, false);
    };
    LEAGUE_CHECK(!audio.muted());
    press("mute");
    LEAGUE_CHECK(audio.muted());

    // Draw the reminder on the screen.
    engine.draw(1);
    press("debug_pause");
    press("mute");
    LEAGUE_CHECK(!audio.muted());
}
