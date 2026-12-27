# Course schedule

Fourteen weeks, with two meetings a week. You start by changing one number in a
finished game, and you end with a game of your own.

| Week | Topic | Due |
|---|---|---|
| [1](#week-1-getting-started) | Getting started: build, run, change | Setup works |
| [2](#week-2-functions-types-and-the-game-loop) | Functions, types, and the game loop | |
| [3](#week-3-references-pointers-and-drawing) | References, pointers, and drawing | |
| [4](#week-4-classes-input-and-scenes) | Classes, input, and scenes | |
| [5](#week-5-ownership-lists-and-the-world) | Ownership, lists, and the world | |
| [6](#week-6-pong) | Collisions, and Pong | **Assignment 1** |
| [7](#week-7-physics) | Physics | Midterm |
| [8](#week-8-contacts-movement-and-level-design) | Contacts, movement, and level design | |
| [9](#week-9-lua) | Lua | |
| [10](#week-10-how-lua-reaches-c) | How Lua reaches C++ | **Assignment 2** |
| [11](#week-11-data-builds-and-your-own-project) | Data, builds, and your own project | Project idea |
| [12](#week-12-sound-polish-and-tests) | Sound, polish, and tests | **Assignment 3** |
| [13](#week-13-project-studio) | Project studio | Playable version |
| [14](#week-14-show-your-game) | Show your game | **Final project** |

**How to use this page**

- **Slides** are the numbers in the corner of the [C++ slides](cpp_slides.md). You
  only see them if you open the slides with [Marp](https://marp.app). If you read
  them on GitHub, use the [list of parts](#which-slides-are-where) instead.
- **Read** the files before the second meeting. You will not understand every
  line, and you do not have to. Read the comments first.
- **Try** is practice. It is not handed in. Undo your changes afterwards, unless
  you like them.

## Week 1: Getting started

By the end of this week, you can change a game and see the result.

- **Meeting 1:** What a game engine is. [Set up your computer](setup.md), and play
  both games. Slides 1-3 and 100.
- **Meeting 2:** Variables, conditions and loops. Slides 4-13.
- **Read:** `samples/pong/main.cpp`, and the top of `samples/pong/pong.cpp`, down
  to `winningScore`.
- **Try:** Make the ball in Pong twice as fast. Then forget a semicolon on purpose,
  and read what the compiler says. Slide 117 helps.
- **Due:** Pong runs on your own computer, or on one in the lab.

## Week 2: Functions, types, and the game loop

By the end of this week, you can explain what happens 60 times a second.

- **Meeting 1:** Leaving loops, `switch`, and functions. Slides 14-19, with the first
  "Decipher this".
- **Meeting 2:** Making your own types. Slides 20-26. Then the game loop, and why every
  step has the same length.
- **Read:** `engine/math/vec2.hpp`, `engine/platform/clock.hpp`, and the comment called
  "THE MAIN LOOP" in `engine/core/engine.cpp`.
- **Try:** Run `starter`, and change its colour, size and speed. Press F2 to pause it,
  and F3 to move one step at a time. How far does the square go in one step? Work it out
  first. Then click the square to see its position, hold an arrow key, and press F3.

## Week 3: References, pointers, and drawing

By the end of this week, you can tell a copy from the real thing.

- **Meeting 1:** `&`, `*` and `->`. Slides 27-35. This is a hard topic, so take the whole
  meeting for it.
- **Meeting 2:** Drawing. Metres and pixels, the camera, sprites and layers.
- **Read:** `engine/math/shapes.hpp`, `engine/services/renderer.hpp`, and
  `drawTexture()` in `engine/services/renderer.cpp`.
- **Try:** In `starter`, spawn five squares in different colours and on different layers.
  Let the first one follow the mouse.

## Week 4: Classes, input, and scenes

By the end of this week, you can read a class, and write a small one.

- **Meeting 1:** Header and source files, and classes. Slides 36-47.
- **Meeting 2:** `virtual` and `override`, and how a game is divided into scenes. Slides
  75-77. [Assignment 1](../assignments/1_pong_rules.md) is handed out.
- **Read:** `engine/platform/window.hpp`, `engine/services/input.hpp`, and
  `engine/core/scene.hpp`.
- **Try:** Give `starter` a title screen of its own. `TitleScene` in `pong.cpp` shows you
  how.

## Week 5: Ownership, lists, and the world

By the end of this week, you know who has to clean up, and why it is never you.

- **Meeting 1:** Ownership and moving. Slides 48-58. Slides 59 and 60 are for the curious.
- **Meeting 2:** Lists, maps and `std::optional`. Slides 61-70. Then entities, components,
  and why the world waits before it adds or removes anything.
- **Read:** `engine/world/entity.hpp`, and `engine/world/world.hpp`. Skip the functions
  marked "ADVANCED".
- **Try:** In `starter`, spawn a square each time that you press Space, and destroy the
  oldest one when there are more than ten.

## Week 6: Pong

By the end of this week, you have read a complete game.

- **Meeting 1:** How to read code by somebody else. Slides 83-88. Then walk through
  `PlayScene` in `pong.cpp` together.
- **Meeting 2:** Show each other your version of Pong. What was harder than you expected?
- **Read:** All of `samples/pong/pong.cpp`, and `Engine::step()` in
  `engine/core/engine.cpp`.
- **Try:** Change how strongly the ball turns when it hits the edge of a paddle. Look for
  `offset`.
- **Due:** [Assignment 1](../assignments/1_pong_rules.md), before the second meeting.

## Week 7: Physics

By the end of this week, you know what Box2D does for you, now that you have seen a
collision written by hand.

- **Meeting 1:** Bodies and shapes. Static, kinematic and dynamic. Mass, friction and
  bounce.
- **Meeting 2:** Midterm, about weeks 1 to 6.
- **Read:** `engine/systems/physics.hpp`, and `struct Body` in `engine/world/entity.hpp`.
- **Try:** In `samples/platformer/prefabs.lua`, change the `bounce`, `density` and
  `friction` of the crate and the ball. **Write down what you expect** before you run it.
  To begin with the last level, change `"level1"` to `"level3"` in
  `samples/platformer/main.cpp`, and build. After each change to the prefabs, press R.

## Week 8: Contacts, movement, and level design

By the end of this week, you can explain how the player knows that it may jump.

- **Meeting 1:** Contacts, normals, sensors and raycasts. How a character moves, and why
  "coyote time" makes a game feel fair.
- **Meeting 2:** Level design. Read the ideas at the top of `level2.lua`, and play each
  other's levels.
- **Read:** `collectContacts()`, `ground()` and `raycast()` in
  `engine/systems/physics.cpp`, and the three files in `samples/platformer/levels`.
- **Try:** Design a level, and bring it to the second meeting. Then pause the platformer
  with F2, press F1, and go through one landing with F3. In which step does "standing on"
  change?

## Week 9: Lua

By the end of this week, you can write a script for something in a game.

- **Meeting 1:** The language Lua, and how it differs from C++. Tables, `local`, `nil` and
  functions.
- **Meeting 2:** Scripts. `self`, `start`, `update` and `on_contact`.
  [Assignment 2](../assignments/2_new_enemy.md) is handed out.
- **Read:** `scripts/player.lua`, `scripts/slime.lua` and `scripts/platform.lua`, all in
  `samples/platformer`, and the [Lua reference](../README.md#lua-reference).
- **Try:** Give the player a second jump in the air. Keep the game running while you work,
  and just save the script.

## Week 10: How Lua reaches C++

By the end of this week, you can follow a call from a script into the engine.

- **Meeting 1:** Lambdas. Slides 71-74. Then exceptions, casts, templates, and functions as
  values. Slides 78-81.
- **Meeting 2:** Follow `world.destroy(id)` from the script to `World::flush()`.
  [Assignment 3](../assignments/3_engine_function.md) is handed out.
- **Read:** `engine/script/bindings.cpp`, and `engine/world/world.cpp`. The other files in
  `engine/script` are the hardest part of the engine, so they are optional.
- **Try:** Make three different mistakes in a script. What does the engine do each time?
- **Due:** [Assignment 2](../assignments/2_new_enemy.md), before the second meeting.

## Week 11: Data, builds, and your own project

By the end of this week, you have a project of your own that builds.

- **Meeting 1:** Games made of data: prefabs, levels, and reloading while the game runs.
  Then how a program is built. Slides 91-97.
- **Meeting 2:** CMake, and adding a game. Slides 98-112. Slides 100 to 104, 108 and 109 matter
  most.
- **Read:** `CMakeLists.txt`, and the example at the top of `engine/script/prefab.cpp`.
- **Try:** Copy `starter` or `starter_lua`, and give the copy your game's name. Build it.
- **Due:** Your [project idea](#the-final-project), on half a page.

## Week 12: Sound, polish, and tests

By the end of this week, you know why a small sound can matter more than a large feature.

- **Meeting 1:** Sound, music and animation, and why files are only loaded once. Slides
  89-90.
- **Meeting 2:** Testing. Slide 82, `tests/check.hpp`, and one test from
  `tests/test_platformer.cpp`.
- **Read:** `engine/services/audio.hpp`, `engine/services/assets.cpp`, and the part about
  tunes in `tools/make_assets.py`.
- **Try:** Change the tune of the platformer, run `python3 tools/make_assets.py`, and
  listen. Then press F4, and play without any sound. What is missing?
- **Due:** [Assignment 3](../assignments/3_engine_function.md), before the second meeting.

## Week 13: Project studio

By the end of this week, somebody else has played your game.

- **Meeting 1:** Work on your project, with help.
- **Meeting 2:** Playtest. Watch others play your game, and **say nothing**. Write down
  where they get stuck.
- **Try:** Build your game with the `release` preset, and compare it with `debug`.
- **Due:** A version that can be played from beginning to end, even if it is ugly.

## Week 14: Show your game

- **Meetings 1 and 2:** Everybody shows their game. Play it for two minutes, show one piece
  of code that you are proud of, and tell us about one bug that was hard to find.
- **Due:** [The final project](#the-final-project).

## Which slides are where

| Part | Slides | | Part | Slides |
|---|---|---|---|---|
| 1: The basics | 4-19 | | 7: The standard library | 63-74 |
| 2: Making your own types | 20-26 | | 8: Bigger ideas | 75-82 |
| 3: References and pointers | 27-35 | | 9: Reading real engine code | 83-90 |
| 4: Files | 36-40 | | 10: Build systems | 91-97 |
| 5: Classes | 41-47 | | 11: CMake | 98-112 |
| 6: Ownership | 48-62 | | 12: Cheat sheet | 113-118 |

The cheat sheet is not in any week, because it is useful in all of them.

## The final project

Make a small game of your own, with L.E.A.G.U.E. Begin with a copy of `samples/starter`
for C++, or of `samples/starter_lua` for Lua.

| Week | What you hand in |
|---|---|
| 11 | **An idea.** What does the player do? How do they win or lose? What will you leave out if there is no time? |
| 13 | **A playable version.** It has a beginning and an end. |
| 14 | **The finished game,** with a README that explains how to build and play it. |

Your game needs:

- a clear goal, and a way to win or lose
- at least one thing that the sample games do not have
- at least one part that you wrote in C++
- comments in the [style of this project](../README.md#how-the-comments-are-written)

**Keep it small.** One good idea on one screen is better than half of a large one. Pong has
only 300 lines, and nearly half of them are comments.

## Notes for teachers

- **This is a starting point.** Move the dates to fit your holidays and your midterm. The
  project rules are a suggestion too, and there are no weights for the grades.
- **Weeks 3, 5 and 10 are the hardest.** If you fall behind, shorten the second half of week
  10 (slides 78-81) and week 11 (slides 105-107), and keep the project weeks.
- **There is no assignment about physics.** Weeks 7 and 8 have exercises instead.
- **The slide numbers change** if you add or remove a slide.
- [The assignments](../assignments/README.md#notes-for-teachers) have notes of their own.
