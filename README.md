# L.E.A.G.U.E

**L**aker **E**ducationally **A**ccessible **G**ame **U**nraveling **E**ngine

A small 2D game engine in C++20, written to be read by people who are still
learning to program. It has about as many lines of comments as lines of code, and
each new idea is explained the first time you meet it. It uses SDL3 for the
window, input, drawing and sound, Box2D for physics, and Lua for game scripts.

**New here?** [Set up your computer](docs/setup.md), play the two games, and then
follow the [reading order](#reading-order). After that, try the
[assignments](assignments/README.md). For a whole course, there is a
[schedule for 14 weeks](docs/schedule.md).

## Build and run

The [setup guide](docs/setup.md) explains every step, for Windows, macOS and Linux.
In short, you need CMake 3.25 or newer, Ninja, Git, and a C++20 compiler. The first
configure downloads the libraries, so it needs an internet connection. On Linux,
SDL also needs its [development packages](https://wiki.libsdl.org/SDL3/README-linux).

```bash
cmake --preset debug
cmake --build --preset debug
./build/pong
./build/platformer
```

The debug build is slower, but it catches most memory errors and shows the line. Use the
`release` preset (which builds into `build-release`) to measure performance.

| Key | Action |
|---|---|
| Arrows or WASD | Move |
| Space | Jump, or start Pong |
| R | Restart the level (platformer) |
| F1 | Show physics shapes |
| F2 | Pause, or go on |
| Click, during a pause | Inspect something: its position, its speed, and what its script remembers |
| F3 | Pause, and move forward by one step (1/60 of a second) |
| F4 | Sound off, or on again |
| Escape | Quit |

**Try this first:** run the platformer, change `jump_speed` in
`samples/platformer/scripts/player.lua`, and save. The running game changes.
Then add a typing mistake and save again.

**When something behaves strangely,** press F1 to see the physics shapes, and F3 to
go through it one step at a time. Click something to see what it is made of. For a Lua
game, that includes the values in `self`. Keys that you press or hold during a pause count in
the next step, so Space and then F3 shows the very beginning of a jump. A script that
you save during a pause is loaded once the game goes on.

## Reading order

**New to C++ or CMake?** Start with the [slides](docs/cpp_slides.md). They explain
just enough to follow this code. They are written for [Marp](https://marp.app),
but you can read them as an ordinary Markdown file too.

You do not need to understand everything at once. Each step builds on the last.

1. `engine/math/vec2.h`: the basics of C++, in the smallest useful file.
2. `engine/math/shapes.h`: rectangles, and a collision test written by hand.
3. `engine/platform/`: `log`, then `window` (constructors, destructors and
   ownership), then `clock`.
4. `samples/pong/pong.cc`: a complete game. Skip what you do not know yet.
5. `engine/core/engine.cc`: `Engine::Run()` and `Engine::Step()`, the main loop.
6. `engine/services/`: drawing, input, sound and files.
7. `engine/world/`: entities and components.
8. `engine/systems/`: physics and sprites.
9. `samples/platformer/`: start with `scripts/player.lua`.
10. `engine/script/`: how Lua and C++ talk to each other. This is the hardest part.

## Where is that explained?

| Idea | File |
|---|---|
| Headers, `#include`, `struct`, `const`, references, operator overloading | `engine/math/vec2.h` |
| `std::optional` | `engine/math/shapes.h` |
| Header and source files | `engine/platform/log.h` |
| Classes, constructors, destructors, ownership (RAII), pointers | `engine/platform/window.h` |
| Exceptions (`throw`) | `engine/platform/window.cc` |
| `auto` | `engine/platform/clock.h` |
| `std::unique_ptr` | `engine/services/renderer.h` |
| `std::vector`, `std::map`, `std::set` | `engine/services/input.h` |
| Lambdas, range-based `for`, `switch` | `engine/services/input.cc` |
| Caching, dependency injection | `engine/services/assets.h` |
| Composition, enums | `engine/world/entity.h` |
| Copying and moving, `std::move`, `&&` | `BodyHandle` in `engine/world/entity.h`, then `world.cc` |
| Binary search | `engine/world/world.cc` |
| Inheritance and virtual functions | `engine/core/scene.h` |
| The game loop and the fixed timestep | `engine/core/engine.cc` |
| Templates, and Lua's tables | `engine/script/script_state.h` |
| Writing a script in Lua | `samples/platformer/scripts/player.lua` |
| Making a level | `samples/platformer/levels/level1.lua` |
| Beginning a game of your own | `samples/starter/main.cc`, or `samples/starter_lua/scripts/player.lua` |
| Tests and macros | `tests/check.h` |
| CMake, libraries and linking | `CMakeLists.txt` |

## How it fits together

Each folder uses only the folders below it.

| Folder | What it does | Course week |
|---|---|---|
| `samples/` | Pong (all C++), a platformer (all Lua), and two almost empty starters | 1, 2, 6, 9-11 |
| `engine/script/` | Runs Lua, and decides what Lua may do | 10-11 |
| `engine/core/` | The main loop, scenes, and the inspector | 2, 4, 6 |
| `engine/systems/` | Physics, and drawing sprites | 3, 7-8 |
| `engine/world/` | Entities, and what they are made of | 5, 10 |
| `engine/services/` | Renderer, input, audio, assets | 3, 4, 12 |
| `engine/platform/` | Window, clock, log | 2, 4 |
| `engine/math/` | Vectors and shapes | 2-3 |

One pass of the loop, from `Engine::Step()`:

1. The scene updates. For a Lua game, this calls every script's `update`.
2. Box2D moves the bodies, and the results are copied into each `Transform`.
3. New contacts are reported, which calls `on_contact` in scripts.
4. Waiting entities are added, and destroyed ones are removed.

## Rules the engine follows

- **Every resource has one owner.** Its destructor frees it.
- **Keep entity ids, not pointers.** Entities move around in memory.
- **Spawning and destroying wait until the end of the step**, so loops are safe.
- **The world is in metres, with +y up.** Only the `Camera` converts to and from
  pixels.
- **Box2D decides where bodies are.** Set velocities, or call `teleport`.
- **A Lua mistake should never crash the engine.** It appears on the screen, and
  that script stops until its file is saved again. A level with a mistake in it is
  not loaded, so the old one carries on.
- **Exceptions are for two things only:** failing to start, and reporting mistakes
  in scripts. They are not used for normal game logic.

## How the code is written

All of the C++ follows the
[Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html).
Please do the same in code that you add. These are the rules you will need most:

| What | How | Example |
|---|---|---|
| Files | `.cc` and `.h` | `world.cc`, `world.h` |
| Types and functions | Capital letters, no `_` | `BodyHandle`, `DrawText()` |
| Functions that only return or set a member | Like a variable | `world()`, `set_camera()` |
| Variables | Small letters, with `_` | `jump_speed` |
| Private members | The same, with `_` at the end | `next_id_` |
| Constants, and the values of an `enum` | `k`, and then capital letters | `kPaddleSpeed` |
| Macros | The project's name first | `LEAGUE_CHECK` |

- Lines are indented by 2 spaces, and stop at 80 columns.
- The body of every `if` and every loop has braces, even if it is a single line.
  Without them, a second line that you add later is not part of the `if`.
- Every header has an include guard, named after its path.
- A path in an `#include` starts from the project's folder.

There are **two deliberate differences**:

- **Exceptions.** Google does not use them, mostly because of its large amount of
  older code. We do, for the [two things above](#rules-the-engine-follows), because
  C++ itself and sol2 use them, and because students will meet them everywhere.
- **More comments.** Google says not to explain what the code plainly does, or how
  C++ works. We do both, because our readers are still learning.

Many other projects use other rules, such as `.cpp` and `.hpp` files. None of them
is the only right one. What matters is that a project keeps to its own.

Three programs check the style, and GitHub runs them after every push. To run them
yourself, you need Python:

```bash
python3 -m venv build/style
./build/style/bin/pip install -r tools/style_requirements.txt
./build/style/bin/python tools/check_style.py
```

On Windows, write `python` instead of `python3`, and `build\style\Scripts` instead
of `build/style/bin`. Add `--fix` to the last command to let `clang-format` repair the
spaces and the line breaks for you.

### Comments

- Every C++ file starts with the copyright and the license, in two lines.
- Every file then has the engine's name, the file's own name, and what it is for.
- Every class says what it is for, and how to use it.
- Every function in a header says what it does, starting with a verb: "Returns the
  size", "Opens a window". A few very similar functions may share one comment.
- Comments beside the code in a `.cc` file explain how it works, and why.
- Comments are full sentences, and lines of comments stop at 80 columns.

## Lua reference

A script returns a table. The engine calls these methods if they exist:

```lua
local Thing = { speed = 3 }          -- shared by every Thing
function Thing:start() end           -- once. self.id is this entity
function Thing:update(dt) end        -- 60 times a second
function Thing:on_contact(other, nx, ny) end  -- the normal points towards us
return Thing
```

| Function | Notes |
|---|---|
| `world.spawn(prefab, x, y)` | Returns the new id |
| `world.destroy(id)`, `world.exists(id)` | |
| `world.position(id)` | Returns x, y |
| `world.tag(id)`, `world.find(tag)` | `find` returns an id or nil |
| `world.script(id)` | That entity's `self`, or nil |
| `world.animate(id, name)`, `world.flip(id, bool)`, `world.tint(id, r, g, b)` | |
| `physics.velocity(id)` | Returns x, y |
| `physics.set_velocity(id, x, y)`, `set_velocity_x(id, x)`, `set_velocity_y(id, y)` | |
| `physics.impulse(id, x, y)`, `physics.teleport(id, x, y)` | |
| `physics.ground(id)` | What it is standing on, or nil |
| `physics.raycast(x, y, dx, dy)` | id, x, y, nx, ny, or nil. Ignores sensors |
| `input.axis("horizontal")`, `input.down(action)`, `input.pressed(action)` | The mouse buttons are `"click"` and `"right_click"` |
| `input.mouse()` | Returns x, y in the world, in metres |
| `input.bind(action, { "X", "Mouse Left" })` | Chooses the keys for an action |
| `audio.play(file, volume)` | Plays a sound once |
| `audio.play_music(file, volume)`, `audio.stop_music()` | Repeats until it is stopped, also in the next level |
| `camera.move(x, y)`, `camera.position()` | |
| `camera.zoom(amount)` | 1 is normal, and 2 is twice as large |
| `world.background({ r, g, b })` | The colour behind everything |
| `hud.set(slot, text)` | A line in the list at the top left |
| `hud.text(slot, text, { x = 0.5, y = 0.5, size = 4, color = { r, g, b } })` | Anywhere. x and y go from 0 to 1, and you can leave out any of the options |
| `hud.clear(slot)`, `log(text)` | |
| `game.load_level(name)` | Values stored in `game` survive level changes |

Entities are described in `prefabs.lua`, and maps are drawn as text in `levels/`.
Saving a script takes effect at once. For prefabs and levels, press R.

## Tests

```bash
ctest --preset debug
```

The tests run without a window. Among other things, a robot plays the first two
platformer levels to the end.
Games accept the same options, which is useful for automatic marking:

```bash
./build/platformer --headless --frames 120 --screenshot picture.png
```

GitHub also builds the engine and runs these tests on Linux, Windows and macOS
after every push that changes code. The results are on the repository's Actions
page, and `.github/workflows/build.yml` explains how it works.

## Deliberate simplifications

These make good exercises, once a measurement shows that they matter:

- Every `Entity` has room for every component. An ECS would store them apart.
- Every sprite is drawn, even off screen.
- Text uses SDL's small built-in font, which covers basic Latin letters only.
- A script can still hang the game on purpose, by hiding an endless loop in `pcall`.
- There is no gamepad support, tilemap renderer, particle system or save file.

## License

L.E.A.G.U.E is Copyright (c) 2024-2026 Ira Woodring, under the
[MIT License](LICENSE). You may use, change and share it, including the slides
and the sample games, as long as you keep the copyright and license notice.

The libraries that CMake downloads have licenses of their own: SDL uses the zlib
license, and Box2D, Lua and sol2 use the MIT License. If you share a program that
you built with the engine, include their notices too.
