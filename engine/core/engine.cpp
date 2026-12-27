// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/core/engine.cpp
//
// The main loop. This is the heart of the engine.

#include "core/engine.hpp"

#include <algorithm>

// std::exception is the parent of all the errors we might catch.
#include <exception>

// Compare these with the header. Only what the header itself needs is included
// there. Whatever just this file needs is included here.
#include "platform/clock.hpp"
#include "platform/log.hpp"
#include "systems/sprites.hpp"

namespace eng {

// Members are created in the order they are listed in the class: the window
// first, because the renderer needs it, and then the renderer, because the
// assets need that. The body is empty, as there is nothing left to do.
Engine::Engine(const Config& c)
    : config(c),
      window(c.title, c.width, c.height, c.headless),
      renderer(window),
      assets(renderer, audio, c.assetFolder),
      services{input, audio, assets} {}

// Makes "next" the current scene.
void Engine::enter(std::unique_ptr<Scene> next) {
    // Three things happen in this short line:
    // - The scene that we had until now is destroyed, with everything in it.
    // - "scene" becomes the owner of the new one.
    // - "next" is left empty. It is nullptr from now on.
    //
    // Without std::move, this would be an attempt to COPY the unique_ptr, and
    // the compiler would not allow it. There can only be one owner.
    //
    // From here on we must write "scene", and never "next". Following an empty
    // pointer would crash the game.
    scene = std::move(next);

    // Let the new scene set itself up.
    scene->start(services);

    // Whatever start() spawned should be there for the very first step.
    scene->world.flush();

    // Do not slide the camera in from wherever it was before.
    scene->world.camera.previousCenter = scene->world.camera.center;
}

// A public name for the same thing.
//
// The scene is handed on twice: the caller gives it to "first", and we give it
// to enter(). A parameter with a name is never moved by itself, even if it is
// about to disappear. So we have to write std::move.
void Engine::start(std::unique_ptr<Scene> first) { enter(std::move(first)); }

// The order matters:
// 1. Remember where everything is now.
// 2. Let the game decide what to do.
// 3. Move everything.
// 4. Tell the game what bumped into what.
// 5. Add and remove entities, now that nobody is looping over them.
void Engine::step() {
    World& world = scene->world;

    // 1. Remember. This is needed to draw smoothly in between steps.
    world.camera.previousCenter = world.camera.center;

    // "Entity&" with the & is important. Without it, "e" would be a copy, and
    // we would be changing the copy instead of the real entity.
    for (Entity& e : world.entities()) e.previous = e.transform;

    // Keys that work in every game. "!showBodies" is the opposite of what it
    // was, so F1 turns the view on and off.
    if (input.pressed("quit")) input.requestQuit();
    if (input.pressed("debug")) showBodies = !showBodies;

    // 2. The game's own rules, such as "jump if Space was pressed".
    scene->update(services, stepTime);

    // 3. Physics.
    scene->physics.step(world, stepTime);

    // 4. Contacts.
    for (const Contact& contact : scene->physics.contacts()) scene->onContact(services, contact);

    // 5. Tidy up.
    animateSprites(world, stepTime);
    world.flush();
    input.endStep();

    // Only change scene here, at the very end. If a scene were deleted in the
    // middle of its own update(), it would crash.
    //
    // With std::move, we let enter() take the new scene out of the old one.
    // This has to happen before the old scene is destroyed. Otherwise the new
    // one, which it owns, would be destroyed too.
    if (scene->next) enter(std::move(scene->next));
}

// Copy the camera, so that we can adjust it for this one picture.
void Engine::draw(float alpha) {
    Camera camera = scene->world.camera;
    camera.center = lerp(camera.previousCenter, camera.center, alpha);

    // From now on, everything is drawn as this camera sees it.
    renderer.setCamera(camera);

    // Later things are painted over earlier ones, so draw from back to front.
    renderer.begin(scene->background);
    drawSprites(scene->world, renderer, alpha);
    if (showBodies) drawBodies(scene->world, renderer, alpha);
    scene->drawOverlay(renderer);
}

// THE MAIN LOOP
//
// Every game has a loop like this: read the input, update the game, draw it,
// and repeat until the player quits. The question is how much time should pass
// in each update.
//
// First idea: measure how long the last picture took, and move by that much. It
// sounds right, but it makes the physics different on every computer. On a slow
// one, the steps are so large that a ball can jump right through a wall.
//
// Better idea: always move by the same small step, and take as many steps as
// are needed to keep up with the clock. This is called a FIXED TIMESTEP.
//
// Think of the accumulator as a jar of time. Every picture pours some in, and
// every step takes 1/60 of a second out.
//
// - Slow computer, 30 pictures a second: 2 steps for each picture.
// - Fast screen, 120 pictures a second: a step for every other picture. In
//   between, draw() blends the positions, so it still looks smooth.
void Engine::run() {
    // The game always advances in steps of exactly 1/60 s, however fast the
    // computer is. The accumulator holds real time not yet turned into steps.
    float accumulator = 0;

    // How many steps we have taken so far.
    int steps = 0;
    Clock clock;

    // How much real time has passed since the last time round?
    while (!input.quitRequested()) {
        const float elapsed = clock.restart();

        // If the computer goes to sleep for an hour, there would be 216,000
        // steps to catch up on! With the cap, the game just pauses instead.
        //
        // With a step limit, ignore real time: every run is then identical.
        // Otherwise cap long pauses, or the game would try to catch up forever.
        accumulator += config.maxSteps > 0 ? stepTime : std::min(elapsed, 0.25f);

        // Find out what the player has done.
        input.poll();

        // Take steps until there is less than one step's worth of time in the
        // jar.
        while (accumulator >= stepTime && !input.quitRequested()) {
            step();
            accumulator -= stepTime;

            // Count the step, and stop if that was the last one we were asked
            // for.
            if (++steps == config.maxSteps) input.requestQuit();
        }

        // What is left in the jar tells us how far we are towards the next
        // step, from 0 to 1.
        draw(accumulator / stepTime);
        // Read the picture before present(), which may discard it.
        if (input.quitRequested() && !config.screenshot.empty())
            renderer.saveScreenshot(config.screenshot);
        renderer.present();
    }
}

int runGame(Config config, std::unique_ptr<Scene> (*makeFirstScene)(), int argc, char** argv) {
    // If anything inside "try" throws an error, we jump to "catch" below. On
    // the way there, every object that was made is destroyed properly.
    try {
        // argv[0] is the name of the program itself, so start from 1.
        // "argv[++i]" moves on to the next word, which is the value for this
        // option.
        for (int i = 1; i < argc; ++i) {
            // A chain of if and else: only the first one that fits is used.
            const std::string option = argv[i];
            if (option == "--headless") config.headless = true;
            else if (option == "--frames" && i + 1 < argc) config.maxSteps = std::stoi(argv[++i]);
            else if (option == "--screenshot" && i + 1 < argc) config.screenshot = argv[++i];
            else logError("Ignoring unknown option " + option);
        }

        // Here the whole engine comes to life. When this block ends, it is
        // destroyed, and the window closes.
        Engine engine(config);

        // Make the first scene, and play until the player quits.
        engine.start(makeFirstScene());
        engine.run();

        // The number that a program returns tells the computer how it went. By
        // custom, 0 means success, and anything else means failure.
        return 0;
    } catch (const std::exception& e) {
        logError(e.what());
        return 1;
    }
}

}  // namespace eng
