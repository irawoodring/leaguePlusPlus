// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/test_scripts.cpp
//
// Checks that Lua works, and above all that it fails well.
//
// Anybody can write a script, and everybody makes mistakes. Most of these tests
// give the engine a bad script on purpose. The engine must survive it, and
// explain what was wrong.
//
// HOW THE TINY SCRIPTS ARE WRITTEN
// They are Lua code, inside C++ text. "\n" starts a new line. C++ joins pieces
// of text that follow one another, so a script can be spread over many lines.

#include <chrono>
#include <filesystem>

// For writing files.
#include <fstream>

#include "check.hpp"
#include "core/engine.hpp"
#include "script/script_scene.hpp"

// The names that we use from the engine.
using eng::Camera;
using eng::Config;
using eng::Engine;
using eng::Entity;
using eng::ScriptScene;
using eng::Vec2;

// A short nickname for the file system library.
namespace fs = std::filesystem;

namespace {

// Makes a small Lua game in a temporary folder, and deletes it afterwards.
//
// A whole game, with one script, a few prefabs, and one small level.
struct TinyGame {
    fs::path folder;

    // A pointer, so that we decide when it is created and destroyed. The files
    // have to exist before the engine starts.
    std::unique_ptr<Engine> engine;

    // Use the time to make up a folder name that nobody else is using.
    explicit TinyGame(const std::string& script) {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        folder = fs::temp_directory_path() / ("engine_test_" + std::to_string(stamp));

        // The engine expects these two folders in every game.
        fs::create_directories(folder / "scripts");
        fs::create_directories(folder / "levels");

        // The script under test. The test decides what is in it.
        write("scripts/thing.lua", script);

        // A thing with the script, a floor, and a prefab with a mistake in it.
        write("prefabs.lua",
              "return { thing = { tag='thing', script='thing', body={ type='dynamic', gravity=0 } },"
              " floor = { tag='floor', merge=true, body={ type='static' } },"
              " typo = { body={ type='wobbly' } } }");

        // One thing at the top left, and two pieces of floor with a gap between
        // them.
        write("levels/one.lua",
              "return { legend={ T='thing', ['#']='floor' }, rows={ 'T    ', '## ##' } }");

        // Start the engine with our tiny game.
        Config config;
        config.headless = true;
        engine = std::make_unique<Engine>(config);
        engine->start(std::make_unique<ScriptScene>(folder, "one"));
    }

    // Close the engine first, and then delete the files that it was using. As
    // this is a destructor, it happens even if the test fails.
    ~TinyGame() {
        engine.reset();
        fs::remove_all(folder);
    }

    // An ofstream is a file that you write to with "<<", just like std::cout.
    void write(const std::string& file, const std::string& text) const {
        std::ofstream(folder / file) << text;
    }

    // Saves the script again, as you would in your editor. We also move the
    // time of the file forward, because a test is so fast that the clock might
    // not have changed at all.
    void rewriteScript(const std::string& text) const {
        const fs::path file = folder / "scripts/thing.lua";

        // When was it last saved? If it does not exist, use the time now.
        const auto before = fs::exists(file) ? fs::last_write_time(file) : fs::file_time_type::clock::now();
        write("scripts/thing.lua", text);
        fs::last_write_time(file, before + std::chrono::seconds(2));
    }

    // Some short names, to keep the tests readable.
    void step(int count = 1) const { for (int i = 0; i < count; ++i) engine->step(); }
    ScriptScene& scene() const { return static_cast<ScriptScene&>(engine->currentScene()); }

    // What the script has written on the screen. That is how our tiny scripts
    // tell the test what they have seen.
    std::string hud(const std::string& slot) const {
        // Look up one line of the HUD. If it is not there, return empty text.
        const auto& lines = scene().getScripts().hud();
        const auto found = lines.find(slot);
        return found == lines.end() ? "" : found->second;
    }

    // The latest mistake that a script has made, if any.
    const std::string& error() const { return scene().getScripts().error(); }

    // Returns true if the error message contains this text. npos means "not
    // found".
    bool errorHas(const std::string& text) const { return error().find(text) != std::string::npos; }
};

}  // namespace

// Is everything where the map says it should be?
TEST(scripts, levels_place_entities_and_merge_tiles) {
    // The smallest possible script: a table with nothing in it.
    TinyGame game("return {}");

    // Always check this as well. A test might pass by accident, just because
    // the script stopped early.
    CHECK(game.error().empty());
    CHECK(game.scene().world.entities().size() == 3);  // the thing and two floors

    // In the first column of the second row from the bottom: x = 0.5, y = 1.5.
    const Entity* thing = game.scene().world.findTag("thing");
    CHECK_NEAR(thing->transform.position.x, 0.5f, 1e-5f);
    CHECK_NEAR(thing->transform.position.y, 1.5f, 1e-5f);

    // Two tiles were joined into one. It is 2 wide, and its middle is at x = 1.
    const Entity* floor = game.scene().world.findTag("floor");
    CHECK_NEAR(floor->transform.position.x, 1, 1e-5f);
    CHECK_NEAR(floor->body->size.x, 2, 1e-5f);
}

// The script counts its own updates, and shows the number.
TEST(scripts, start_runs_once_and_update_every_step) {
    // Written out, the script looks like this:
    //
    //     local T = { n = 0 }
    //     function T:start()
    //         hud.set('id', tostring(self.id == world.find('thing')))
    //     end
    //     function T:update(dt)
    //         self.n = self.n + 1
    //         hud.set('n', tostring(self.n))
    //     end
    //     return T
    //
    // Single quotation marks work for text in Lua as well. They are handy here,
    // because C++ has already taken the double ones.
    TinyGame game("local T = { n = 0 }\n"
                  "function T:start() hud.set('id', tostring(self.id == world.find('thing'))) end\n"
                  "function T:update(dt) self.n = self.n + 1; hud.set('n', tostring(self.n)) end\n"
                  "return T");

    // Five steps, so there should have been five updates.
    game.step(5);
    CHECK(game.error().empty());

    // self.id is right, and start() has run.
    CHECK(game.hud("id") == "true");
    CHECK(game.hud("n") == "5");
}

// Adding 1 to nil is impossible, and that is in line 3.
TEST(scripts, an_error_names_the_line_and_does_not_crash) {
    TinyGame game("local T = {}\nfunction T:update(dt)\n  local x = nil + 1\nend\nreturn T");

    // The mistake happens in the first step. In the others, the script is
    // switched off, and the engine carries on.
    game.step(3);

    // The message says which file, and which line. That is what you need to
    // know.
    CHECK(game.errorHas("thing.lua:3"));
}

// Entity 999 does not exist. In C++, this kind of mistake could crash.
TEST(scripts, using_a_dead_entity_is_a_lua_error) {
    TinyGame game("local T = {}\nfunction T:update(dt)\n  world.tag(999)\nend\nreturn T");
    game.step();

    // A clear message, with the number that was wrong.
    CHECK(game.errorHas("there is no entity 999"));
}

// destroy() needs a number, and not a word.
TEST(scripts, wrong_argument_types_are_lua_errors) {
    TinyGame game("local T = {}\nfunction T:update(dt) world.destroy('hello') end\nreturn T");
    game.step();

    // sol writes this message. We only check that there is one.
    CHECK(!game.error().empty());
}

// "while true do end" never ends. If this test hangs, the protection is broken.
TEST(scripts, endless_loops_are_stopped) {
    TinyGame game("local T = {}\nfunction T:update(dt) while true do end end\nreturn T");
    game.step();

    // This proves two things: the loop was stopped, and we were told why.
    CHECK(game.errorHas("ran for too long"));
}

// io and os would let a script read or delete your files. They must be nil.
TEST(scripts, files_are_out_of_reach) {
    // The script checks for itself that the dangerous parts are missing. "a ==
    // nil" is true if there is no such thing.
    TinyGame game("local T = {}\nfunction T:start()\n"
                  "hud.set('safe', tostring(io == nil and os == nil and require == nil and dofile == nil)) end\n"
                  "return T");
    game.step();
    CHECK(game.hud("safe") == "true");
}

// Start with nonsense, then save a good version, as a programmer would.
TEST(scripts, saving_a_fix_restarts_a_broken_script) {
    // This is not even close to being Lua, so it cannot be loaded.
    TinyGame game("this is not lua");
    game.step();
    CHECK(!game.error().empty());

    // Save a good version, and give the engine time to notice.
    game.rewriteScript("local T = {}\nfunction T:update(dt) hud.set('state', 'fixed') end\nreturn T");
    game.step(40);  // it looks for changes twice a second
    CHECK(game.error().empty());

    // The new version is running, without having to restart the game.
    CHECK(game.hud("state") == "fixed");
}

// The first script stores a value. The second one never sets it, but should
// still be able to see it.
TEST(scripts, reloading_keeps_each_instances_values) {
    // Version 1 sets self.health to 7 when it starts.
    TinyGame game("local T = {}\nfunction T:start() self.health = 7 end\nreturn T");
    game.step();

    // Version 2 only shows the value. It can only know it if "self" was kept.
    game.rewriteScript("local T = {}\nfunction T:update(dt) hud.set('health', tostring(self.health)) end\nreturn T");
    game.step(40);

    // And it did know. So players keep their health while you edit.
    CHECK(game.hud("health") == "7");
    game.rewriteScript("oops(");  // a bad save must leave the good version running
    game.step(40);
    CHECK(!game.error().empty());

    // Version 2 is still there, although version 3 was nonsense.
    CHECK(game.hud("health") == "7");
}

// One level with a mistake in it, and one that does not exist.
TEST(scripts, a_broken_level_keeps_the_old_one) {
    TinyGame game("return {}");

    // The closing bracket is missing.
    game.write("levels/bad.lua", "return {");
    CHECK(!game.scene().getScripts().loadLevel("bad"));

    // There is no file with this name.
    CHECK(!game.scene().getScripts().loadLevel("missing"));
    game.step();

    // The first level is still there: one thing and two floors.
    CHECK(game.scene().world.entities().size() == 3);
}

// The message should mention the word that was wrong.
TEST(scripts, bad_prefabs_are_reported) {
    TinyGame game("return {}");

    // Its body type is 'wobbly', which does not exist.
    CHECK(game.scene().getScripts().spawn("typo", {}) == 0);
    CHECK(game.errorHas("wobbly"));

    // And here the prefab itself does not exist.
    CHECK(game.scene().getScripts().spawn("unknown", {}) == 0);
    CHECK(game.errorHas("no prefab named 'unknown'"));
}

// Destroying yourself in the middle of your own update is a classic way to
// crash a game. Here it has to work.
TEST(scripts, scripts_can_destroy_themselves_and_spawn_others) {
    // In its first update, the script makes a floor, uses it at once, and then
    // destroys itself.
    TinyGame game("local T = {}\nfunction T:update(dt)\n"
                  "local id = world.spawn('floor', 9, 9)\nphysics.set_velocity(id, 0, 0)\n"
                  "world.destroy(self.id) end\nreturn T");
    game.step(3);
    CHECK(game.error().empty());

    // The thing is gone. Two floors came from the level, and one from the
    // script. If it had run a second time, there would be four.
    CHECK(game.scene().world.findTag("thing") == nullptr);
    CHECK(game.scene().world.entities().size() == 3);  // three floors
}

// Every visit adds one to game.visits, which must survive the change of level.
TEST(scripts, levels_can_be_changed_from_lua) {
    // "game.visits or 0" is 0 the first time, when there is no such value yet.
    // The script loads the same level again, until it has been there three
    // times.
    TinyGame game("local T = {}\nfunction T:start() game.visits = (game.visits or 0) + 1\n"
                  "hud.set('visits', tostring(game.visits))\n"
                  "if game.visits < 3 then game.load_level('one') end end\nreturn T");
    game.step(10);
    CHECK(game.error().empty());

    // The number was kept, although everything in the level was made again.
    CHECK(game.hud("visits") == "3");
    CHECK(game.scene().world.entities().size() == 3);
}

// A bug that we once had. If a script was broken from the beginning, fixing it
// ran update(), but never start(). So self.n was missing.
TEST(scripts, fixing_a_script_that_never_loaded_runs_start) {
    TinyGame game("this is not lua");
    game.step();

    // start() sets self.n to 10, and update() counts up from there. Without
    // start(), "self.n + 1" would be nil + 1, which is an error.
    game.rewriteScript("local T = {}\nfunction T:start() self.n = 10 end\n"
                       "function T:update(dt) self.n = self.n + 1; hud.set('n', 'at least ' .. (self.n > 10 and 10 or 0)) end\n"
                       "return T");
    game.step(40);
    CHECK(game.error().empty());
    CHECK(game.hud("n") == "at least 10");
}

// Delete the file, start the game, and then put the file back.
TEST(scripts, a_missing_script_loads_once_it_is_created) {
    TinyGame game("return {}");

    // Start the scene again, now that the file is gone.
    fs::remove(game.folder / "scripts/thing.lua");
    game.engine->start(std::make_unique<ScriptScene>(game.folder, "one"));
    game.step();
    CHECK(!game.error().empty());
    game.rewriteScript("local T = {}\nfunction T:start() hud.set('state', 'found') end\nreturn T");
    game.step(40);
    CHECK(game.error().empty());

    // It was found and loaded as soon as it was there.
    CHECK(game.hud("state") == "found");
}

// Four different mistakes. Each needs a message that helps to put it right.
TEST(scripts, mistakes_in_a_map_are_explained_and_keep_the_old_level) {
    TinyGame game("return {}");

    // Mistake 1: the map uses "?", but the legend does not mention it.
    game.write("levels/symbol.lua", "return { legend={ T='thing' }, rows={ 'T?' } }");
    CHECK(!game.scene().getScripts().loadLevel("symbol"));
    CHECK(game.errorHas("the legend does not say what '?' is"));

    // Mistake 2: the rows have different lengths.
    game.write("levels/uneven.lua", "return { legend={ T='thing' }, rows={ 'T  ', 'T' } }");
    CHECK(!game.scene().getScripts().loadLevel("uneven"));
    CHECK(game.errorHas("row 2 has 1 characters, but row 1 has 3"));

    // Mistake 3: there is no map at all.
    game.write("levels/empty.lua", "return {}");
    CHECK(!game.scene().getScripts().loadLevel("empty"));
    CHECK(game.errorHas("'rows' is missing"));

    // Mistake 4: a row is a number, and not text.
    game.write("levels/type.lua", "return { legend={ T='thing' }, rows={ 5 } }");
    CHECK(!game.scene().getScripts().loadLevel("type"));
    CHECK(game.errorHas("'1' has the wrong type"));

    // After all of that, the first level should still be there, untouched.
    game.step();
    CHECK(game.scene().world.entities().size() == 3);
}

// Break the level, press R, repair it, and press R again.
TEST(scripts, restart_recovers_from_a_broken_level) {
    TinyGame game("return {}");

    // Damage the level that is being played, and press R.
    game.write("levels/one.lua", "return {");
    game.engine->getInput().simulate("restart", true);
    game.step();
    CHECK(!game.error().empty());

    // Repair it. The new version has two things and no floor, so that we can
    // tell it from the old one.
    game.write("levels/one.lua", "return { legend={ T='thing' }, rows={ 'TT' } }");

    // Let go of the key, or the next press would not count as a new one.
    game.engine->getInput().simulate("restart", false);
    game.engine->getInput().simulate("restart", true);
    game.step();
    CHECK(game.error().empty());

    // The repaired level has been loaded.
    CHECK(game.scene().world.entities().size() == 2);
}

// Density must be a number, and "heavy" is not one.
TEST(scripts, prefab_mistakes_name_the_prefab_and_the_field) {
    TinyGame game("return {}");

    // Prefabs are read again with every level, so this takes effect at once.
    game.write("prefabs.lua", "return { thing = { body = { density = 'heavy' } }, floor = {} }");
    CHECK(!game.scene().getScripts().loadLevel("one"));

    // The message gives both the prefab and the field. So you know where to
    // look, even in a file with a hundred prefabs.
    CHECK(game.errorHas("in prefab 'thing'"));
    CHECK(game.errorHas("'density' has the wrong type"));
}

// If the two positions differed, the camera would be seen sliding there.
TEST(scripts, the_camera_cuts_to_a_new_level) {
    TinyGame game("local T = {}\nfunction T:start() camera.move(50, 60) end\nreturn T");

    // A reference, so we always see the camera as it is now.
    const Camera& camera = game.scene().world.camera;
    CHECK(camera.center.x == 50 && camera.previousCenter.x == 50);  // before any step
    CHECK(camera.center.y == 60 && camera.previousCenter.y == 60);
}

// Destroyed things stay in the physics world until the end of the step. The
// engine must hide them, or scripts would be handed ids that no longer work.
TEST(scripts, scripts_never_see_something_already_destroyed) {
    // The thing drops onto a floor, and then destroys the floor under it.
    TinyGame game("local T = {}\n"
                  "function T:update(dt)\n"
                  "  physics.set_velocity(self.id, 0, -2)\n"
                  "  local ground = physics.ground(self.id)\n"
                  "  if not ground then return end\n"
                  "  local x, y = world.position(self.id)\n"
                  "  hud.set('before', tostring(physics.raycast(x, y - 0.6, 0, -0.3) ~= nil))\n"
                  "  world.destroy(ground)\n"
                  "  hud.set('ground', tostring(physics.ground(self.id)))\n"
                  "  hud.set('ray', tostring(physics.raycast(x, y - 0.6, 0, -0.3)))\n"
                  "end\nreturn T");

    // A level of its own for this test, with the thing right above the floor.
    game.write("levels/drop.lua", "return { legend={ T='thing', ['#']='floor' }, rows={ 'T', ' ', '#' } }");

    // The thing sinks slowly, until it is standing on the floor. Then it
    // destroys the floor, and asks again what is underneath.
    game.scene().getScripts().loadLevel("drop");
    game.step(60);
    CHECK(game.error().empty());

    // Both answers must be "nothing", although Box2D still has the floor.
    CHECK(game.hud("ground") == "nil");
    CHECK(game.hud("ray") == "nil");
}

// A script asks where the mouse is, and whether its button was pressed.
TEST(scripts, can_read_the_mouse) {
    TinyGame game("local T = {}\n"
                  "function T:start() camera.move(10, 20) end\n"
                  "function T:update(dt)\n"
                  "  local x, y = input.mouse()\n"
                  "  hud.set('mouse', string.format('%.1f %.1f', x, y))\n"
                  "  if input.pressed('click') then hud.set('click', 'yes') end\n"
                  "end\n"
                  "return T\n");

    // The picture is 1280 by 720, with 64 pixels to a metre. This is one metre
    // to the right of the middle, and one metre down.
    game.engine->getInput().simulateMouse({704, 424});
    game.step(2);
    CHECK(game.hud("mouse") == "11.0 19.0");
    CHECK(game.hud("click").empty());

    game.engine->getInput().simulate("click", true);
    game.step();
    CHECK(game.hud("click") == "yes");
    CHECK(game.scene().getScripts().error().empty());
}

// The inspector shows what a script remembers. "speed" is in both tables, and
// then the value in self is the one that counts.
TEST(scripts, describes_what_a_script_remembers) {
    TinyGame game("local T = { speed = 7, color = 'red' }\n"
                  "function T:start()\n"
                  "  self.speed = 2.5\n"
                  "  self.alive = true\n"
                  "  self.list = { 1, 2 }\n"
                  "end\n"
                  "return T\n");
    game.step();
    const auto thing = game.scene().world.findTag("thing")->id;
    const std::vector<std::string> expected = {
        "SCRIPT: thing", "alive = true", "list = { ... }", "speed = 2.500", "color = \"red\" (shared)"};
    CHECK(game.scene().describe(thing) == expected);

    // A floor has no script, so there is nothing to say.
    CHECK(game.scene().describe(game.scene().world.findTag("floor")->id).empty());

    // A script with a mistake in it stops, and we want to see that.
    game.rewriteScript("local T = {}\nfunction T:update(dt) error('oops') end\nreturn T\n");
    game.scene().getScripts().reloadChangedFiles();
    game.step();
    CHECK(game.scene().describe(thing).at(0) == "SCRIPT: thing (stopped)");
}

// A script may start and stop the music. A file that does not exist is only
// reported in the log, and the script carries on.
TEST(scripts, can_play_music) {
    TinyGame game("local T = {}\n"
                  "function T:start()\n"
                  "  audio.play_music('nothing.wav')\n"
                  "  audio.play_music('nothing.wav', 0.5)\n"
                  "  audio.stop_music()\n"
                  "  hud.set('done', 'yes')\n"
                  "end\n"
                  "return T\n");
    game.step();
    CHECK(game.hud("done") == "yes");
    CHECK(game.scene().getScripts().error().empty());
}

// Text with a place of its own. Every option can be left out.
TEST(scripts, can_put_text_anywhere) {
    TinyGame game("local T = {}\n"
                  "function T:start()\n"
                  "  hud.text('plain', 'Hello')\n"
                  "  hud.text('end', 'GAME OVER', { x = 0, y = 1, size = 8, color = { 255, 0, 0 } })\n"
                  "  hud.text('long', string.rep('x', 500))\n"
                  "  hud.set('gone', 'a')\n"
                  "  hud.clear('gone')\n"
                  "  hud.set('moved', 'in the list')\n"
                  "  hud.text('moved', 'somewhere else')\n"
                  "end\n"
                  "return T\n");
    game.step();
    CHECK(game.scene().getScripts().error().empty());

    const auto& texts = game.scene().getScripts().texts();
    CHECK(texts.size() == 4);
    CHECK(texts.at("plain").place.x == 0.5f);
    CHECK(texts.at("end").place.y == 1);
    CHECK(texts.at("end").size == 8);
    CHECK(texts.at("end").color.g == 0);

    // One slot is never in both places.
    CHECK(game.scene().getScripts().hud().empty());

    // Even the text that is far too long must be drawn without trouble.
    game.engine->draw(1);

    // A new level begins with an empty screen.
    game.rewriteScript("return {}");
    game.scene().getScripts().reloadChangedFiles();
    game.scene().getScripts().restartLevel();
    CHECK(game.scene().getScripts().texts().empty());
}

// How the game looks can be decided in Lua as well.
TEST(scripts, can_change_background_and_zoom) {
    TinyGame game("local T = {}\n"
                  "function T:start()\n"
                  "  world.background({ 10, 20, 30 })\n"
                  "  camera.zoom(2)\n"
                  "end\n"
                  "return T\n");
    game.step();
    CHECK(game.scene().background.r == 10);
    CHECK(game.scene().background.b == 30);
    CHECK(game.scene().world.camera.pixelsPerUnit == 128);
}

// A script chooses its own keys. The mistakes must be explained, and must not
// stop the engine.
TEST(scripts, can_choose_keys) {
    //
    // The extra curly brackets close this game before the next one begins. When
    // a Window closes, it shuts down SDL for the whole program. So there must
    // never be two games at the same time.
    {
        TinyGame good("local T = {}\n"
                      "function T:start() input.bind('shoot', { 'X', 'Mouse Left' }) end\n"
                      "return T\n");
        good.step();
        CHECK(good.scene().getScripts().error().empty());
    }

    // Each of these is wrong in a different way.
    for (const std::string& mistake : std::vector<std::string>{"input.bind('shoot', { 'Mouse Lefft' })", "input.bind('shoot', 'X')",
                                      "input.bind('shoot', { {} })", "camera.zoom(0)",
                                      "hud.text('a', 'b', { size = 0 })", "hud.text('a', 'b', { x = 'left' })"}) {
        TinyGame bad("local T = {}\nfunction T:start() " + mistake + " end\nreturn T\n");
        bad.step();
        CHECK(!bad.scene().getScripts().error().empty());
    }
}

// The starter must work, because students begin with a copy of it.
TEST(scripts, the_lua_starter_can_be_played) {
    Config config;
    config.headless = true;
    Engine engine(config);
    engine.start(std::make_unique<ScriptScene>(STARTER_LUA_FOLDER, "level1"));
    auto& scene = static_cast<ScriptScene&>(engine.currentScene());
    const float before = scene.world.findTag("player")->transform.position.x;

    // Walk to the right for long enough to reach the wall, which stops us.
    engine.getInput().simulate("right", true);
    for (int i = 0; i < 60; ++i) engine.step();
    CHECK_NEAR(scene.world.findTag("player")->transform.position.x, before + 6, 0.2f);
    for (int i = 0; i < 180; ++i) engine.step();
    CHECK_NEAR(scene.world.findTag("player")->transform.position.x, 18.6f, 0.1f);
    CHECK(scene.getScripts().error().empty());
}

// The side walls are stacks of separate tiles, and a player with sharp corners
// gets caught on the joins. So push against each wall while sliding along it.
TEST(scripts, the_lua_starter_slides_along_every_wall) {
    // One line of the table: which wall to push against, which way to slide,
    // and where that must end. The room's corners are at 1.4 and 18.6 across,
    // and at 1.4 and 9.6 up.
    struct Slide {
        std::string push, along;
        Vec2 end;
    };
    for (const Slide& slide : std::vector<Slide>{{"left", "up", {1.4f, 9.6f}},
                                                 {"left", "down", {1.4f, 1.4f}},
                                                 {"right", "up", {18.6f, 9.6f}},
                                                 {"right", "down", {18.6f, 1.4f}},
                                                 {"up", "right", {18.6f, 9.6f}},
                                                 {"up", "left", {1.4f, 9.6f}},
                                                 {"down", "right", {18.6f, 1.4f}},
                                                 {"down", "left", {1.4f, 1.4f}}}) {
        Config config;
        config.headless = true;
        Engine engine(config);
        engine.start(std::make_unique<ScriptScene>(STARTER_LUA_FOLDER, "level1"));
        auto& scene = static_cast<ScriptScene&>(engine.currentScene());

        // Four seconds are enough to reach any wall, and to cross the room.
        engine.getInput().simulate(slide.push, true);
        for (int i = 0; i < 240; ++i) engine.step();
        engine.getInput().simulate(slide.along, true);
        for (int i = 0; i < 240; ++i) engine.step();

        const Vec2 position = scene.world.findTag("player")->transform.position;
        CHECK_NEAR(position.x, slide.end.x, 0.1f);
        CHECK_NEAR(position.y, slide.end.y, 0.1f);
    }
}
