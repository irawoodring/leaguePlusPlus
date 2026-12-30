---
marp: true
title: Enough C++ and CMake to read L.E.A.G.U.E
paginate: true
style: |
  section { font-size: 26px; padding: 50px 60px; justify-content: flex-start; }
  section.lead { justify-content: center; }
  h1 { font-size: 42px; }
  pre { font-size: 21px; line-height: 1.35; }
  table { font-size: 23px; }
---

<!-- _class: lead -->

# Enough C++ and CMake to read L.E.A.G.U.E

**L**aker **E**ducationally **A**ccessible **G**ame **U**nraveling **E**ngine

---

# What these slides are for

You are going to **read** a game engine. Reading code needs less C++ than writing it.

- Each slide covers one idea, with a small example.
- Code that starts with a file name comes from the engine. Open that file and find it!
- **Decipher this** slides are practice. The answer is on the next slide.

You do not need to remember everything. The last part is a cheat sheet.

---

# The parts

1. The basics: values, choices, loops, functions
2. Making your own types
3. References and pointers
4. Files: `.h` and `.cc`
5. Classes
6. Ownership: who cleans up?
7. The standard library
8. Bigger ideas: inheritance, exceptions, templates
9. Reading real engine code
10. Build systems
11. CMake
12. Cheat sheet

---

<!-- _class: lead -->

# Part 1: The basics

---

# A program starts at `main`

```cpp
#include <iostream>

int main() {
  std::cout << "Hello!\n";   // Print some text.
  return 0;                  // 0 means "all went well".
}
```

- `#include` brings in code from another file.
- `{ }` mark where a group of instructions begins and ends.
- Every instruction ends with a semicolon `;`
- `//` starts a **comment**. The computer ignores it. It is there for you.

---

# C++ is compiled

```text
pong.cc  ->  compiler  ->  pong (a program you can run)
```

The **compiler** translates the whole program before it runs.

- It checks your code first. Many mistakes never reach the player.
- After a change, you must build again.
- When there are many errors, fix the **first** one. The others are often caused by it.

---

# Variables have a type

```cpp
int lives = 3;
float speed = 7.5f;
bool jumping = false;
std::string name = "Ada";
```

| Type | Holds |
|---|---|
| `int` | whole numbers |
| `float` | numbers with a fraction. The `f` in `7.5f` marks a float |
| `bool` | `true` or `false` |
| `std::string` | text |

The type comes first, then the name. The type never changes.

---

# Changing a value

```cpp
int score = 10;
score = 20;        // Replace it.
score += 5;        // Add 5. The same as: score = score + 5
++score;           // Add 1.
```

`=` means "**store** this", not "these are equal". Read it from right to left.

`-=`, `*=` and `/=` work in the same way.

---

# `const`: this will not change

```cpp
// engine/systems/sprites.cc
const Vec2 half = e.body->size * 0.5f;
```

`const` is a promise, and the compiler enforces it.

- Good news for readers: once you have seen the value, you know it.
- `constexpr` goes further: the value is already known when the program is compiled.

```cpp
// samples/pong/pong.cc
constexpr float kPaddleSpeed = 9;
```

---

# Asking questions

| Code | Means |
|---|---|
| `a == b` | are they equal? (**two** equals signs) |
| `a != b` | are they different? |
| `a < b`, `a >= b` | less than, at least |
| `!a` | **not** a |
| `a && b` | a **and** b |
| `a \|\| b` | a **or** b |

`&&` and `||` stop as soon as they know the answer.

---

# Choices: `if`

```cpp
int lives = 0;
if (lives > 0) {
  std::cout << "Keep going!";
} else {
  std::cout << "Game over";
}
```

You may ask a question just to leave early:

```cpp
// engine/systems/sprites.cc
if (sprite.playing == name) {
  return;
}
```

"If it is already playing, stop here." You will see this **early return** everywhere.

With only one instruction, C++ lets you leave out the `{ }`. **Do not.** If you add a second line later, it would run every time, whatever the answer.

---

# The short `if`: `? :`

```cpp
// samples/pong/pong.cc
const float direction = velocity_.x > 0 ? -1.0f : 1.0f;
```

Read it as a question:

- Is `velocity_.x > 0`?
- **?** If yes, the value is `-1.0f`
- **:** If no, the value is `1.0f`

So a ball that was going right now goes left, and the other way round.

---

# Repeating: `while` and `for`

```cpp
int count = 3;
while (count > 0) {       // Repeat as long as this is true.
  --count;
}

for (int i = 0; i < 3; ++i) {
  std::cout << i;       // Prints 012
}
```

The three parts of a `for`:

**start** `int i = 0` · **keep going while** `i < 3` · **after each turn** `++i`

Counting starts at **0** in C++.

---

# Leaving a loop early

```cpp
// engine/systems/sprites.cc
for (const Entity& e : world.entities()) {
  if (!e.body) {
    continue;
  }
```

- `continue` skips to the next turn of the loop.
- `break` leaves the loop completely.
- `return` leaves the whole function.

Here: "if this entity has no body, go on to the next one".

---

# `switch`: one of many

```cpp
// engine/systems/physics.cc
switch (type) {
  case BodyType::kStatic:
    return b2_staticBody;
  case BodyType::kKinematic:
    return b2_kinematicBody;
  case BodyType::kDynamic:
    return b2_dynamicBody;
}
```

It jumps to the `case` that matches.

If a case does not end with `return` or `break`, the program carries on **into the next case**. That is why you see so many `break`s.

---

# Functions

```cpp
float Half(float x) {
  return x / 2;
}

float width = Half(10);    // width is 5
```

```text
float     half     (float x)
 |         |           |
 gives     its         needs
 back      name        this
```

`void` means that a function gives nothing back. It only **does** something.

---

# Two extras for functions

**Default values.** You may leave these out when you call it:

```cpp
// engine/services/audio.h
void Play(const Sound& sound, float volume = 1);
```

**Overloading.** Two functions may share a name if they take different types. The compiler picks the one that fits:

```cpp
// engine/systems/physics.cc
static b2Vec2 ToB2(Vec2 v) { return {v.x, v.y}; }
```

```cpp
// engine/systems/physics.cc
static b2BodyType ToB2(BodyType type) {
```

---

# Decipher this (1)

```cpp
// engine/services/input.cc
float Input::Axis(const std::string& name) const {
  const bool horizontal = name == "horizontal";
  const float positive = Down(horizontal ? "right" : "up") ? 1.0f : 0.0f;
  const float negative = Down(horizontal ? "left" : "down") ? 1.0f : 0.0f;
  return positive - negative;
}
```

`Down("right")` is true while the player holds that control.

1. What does `Axis("horizontal")` return if only "right" is held?
2. And if both "left" and "right" are held?

---

# Answer (1)

1. It returns **1**, because `positive` is 1 and `negative` is 0.
2. It returns **0**, because 1 - 1 = 0. The player stands still.

The trick is the line with both `=` and `==`:

```cpp
// engine/services/input.cc
const bool horizontal = name == "horizontal";
```

Do the `==` first. Its answer, true or false, is then stored in `horizontal`.

---

<!-- _class: lead -->

# Part 2: Making your own types

---

# `struct`: several values in one

```cpp
struct Point {
  float x = 0;
  float y = 0;
};

Point p{3, 2};       // x is 3, and y is 2.
float height = p.y;  // The dot reaches inside.
```

The values inside are called **members**.

`= 0` gives a **default**. A plain `Point q;` is at (0, 0).

---

# Curly brackets make values

```cpp
Vec2 a{3, 2};        // Make a Vec2.
Vec2 b = {3, 2};     // The same.
Vec2 c{};            // All defaults: (0, 0).
```

If the compiler already knows the type, the name can be left out:

```cpp
// engine/math/vec2.h
inline Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
```

This function returns a `Vec2`, so `{ ... }` must be one.

---

# Teaching `+` to a new type

That function had a strange name: `operator+`. It tells C++ what `+` means for a `Vec2`. This is **operator overloading**.

```cpp
// samples/pong/pong.cc
b.transform.position += velocity_ * dt;
```

Without it, we would have to write the x and y parts out, every time.

When you see `+` or `*` between things that are not numbers, look for an `operator` function.

---

# Functions that belong to a type

A function inside a `struct` or `class` is a **member function**. Call it with a dot:

```cpp
std::string word = "hello";
auto size = word.size();     // 5
```

```cpp
// engine/core/engine.cc
if (input_.Pressed("quit")) {
  input_.RequestQuit();
}
```

"**input**, was *quit* pressed? Then, **input**, request to quit."

---

# `enum class`: a short list of choices

```cpp
// engine/world/entity.h
enum class BodyType { kStatic, kKinematic, kDynamic };
```

A `BodyType` can only be one of these three. We use it with `::`

```cpp
// engine/world/entity.h
BodyType type = BodyType::kDynamic;
```

This is much clearer than a mysterious number such as 2.

---

# `::` means "inside"

A **namespace** is like a surname. It keeps names apart.

| Code | Read it as |
|---|---|
| `std::string` | the `string` in the standard library |
| `league::Vec2` | the `Vec2` in our engine |
| `BodyType::kStatic` | the `kStatic` in `BodyType` |
| `Engine::Step` | the `Step` that belongs to `Engine` |

```cpp
// samples/pong/pong.cc
using league::Vec2;
```

After this line, we may write `Vec2` without the surname.

---

<!-- _class: lead -->

# Part 3: References and pointers

---

# Normally, C++ copies

```cpp
int a = 1;
int b = a;    // b is a copy.
b = 99;       // a is still 1.
```

The same happens when you pass something to a function: it gets its own copy.

That causes two problems:

- The function cannot change the original.
- Copying something large is slow.

---

# `&`: a reference is another name

```cpp
int a = 1;
int& b = a;   // b is another name for a.
b = 99;       // Now a is 99 too!
```

```cpp
// samples/pong/pong.cc
float& y = paddle.transform.position.y;
y = std::clamp(y + amount, -kHalfHeight + 1, kHalfHeight - 1);
```

Changing `y` really moves the paddle. Without the `&`, only a copy would change.

---

# `const &`: look, but do not touch

```cpp
// engine/world/world.h
Entity* FindTag(const std::string& tag);
```

- `&` : do not copy the text, just lend it to me.
- `const` : I promise not to change it.

This is the usual way to pass anything large. You will see it on almost every page.

| Parameter | The function gets |
|---|---|
| `Vec2 v` | its own copy |
| `Entity& e` | the original, and may change it |
| `const Entity& e` | the original, but only to read |

---

# `*`: a pointer holds an address

```cpp
int lives = 3;
int* p = &lives;   // &lives is the address of lives.
*p = 5;            // *p is the thing at that address. lives is now 5.
```

A pointer is like a note that says where something is kept. Unlike a reference:

- it can point at **nothing**, which is written `nullptr`
- it can be changed to point at something else

---

# `->`: a pointer, then a dot

```cpp
// engine/world/world.cc
if (Entity* entity = Find(id)) {
  entity->alive = false;
}
```

`entity->alive` is short for `(*entity).alive`: go to the entity, and take its `alive`.

This line does three things:

1. `Find(id)` returns a pointer, or `nullptr` if there is no such entity.
2. The `if` checks it. A null pointer counts as false.
3. Only then do we follow it. Following a null pointer usually crashes the program.

---

# `&` and `*` have several meanings

It depends on **where** they are:

| Where | `&` | `*` |
|---|---|---|
| after a type | `Entity& e` a reference | `Entity* e` a pointer |
| before a value | `&e` the address of e | `*e` the thing it points to |
| between two values | `a & b` works on bits | `a * b` multiply |

And `&&` between two values means "and".

If you get lost, first ask: is there a **type** in front of it?

---

# Decipher this (2)

```cpp
// engine/world/world.cc
Entity* World::Find(EntityId id) {
  if (Entity* entity = FindIn(active_, id)) {
    return entity;
  }
  return FindIn(pending_, id);
}
```

`active_` and `pending_` are two lists of entities.

1. What does this function give back?
2. When is the second line used?
3. What do you get if nobody has that id?

---

# Answer (2)

1. A **pointer** to an entity.
2. Only if the entity was **not** in `active_`. Then it looks in `pending_`.
3. **`nullptr`**, because `FindIn(pending_, id)` also returns that if it finds nothing.

So everyone who calls `Find()` must check the result first, and they do:

```cpp
// engine/script/bindings.cc
if (Entity* e = s.world.Find(id)) {
  return *e;
}
```

---

<!-- _class: lead -->

# Part 4: Files

---

# Two files for each part

| File | Contains | Like |
|---|---|---|
| `log.h`, a **header** | what exists | the menu |
| `log.cc`, a **source file** | how it works | the kitchen |

```cpp
// engine/platform/log.h
void LogError(const std::string& message);
```

A **declaration** ends with `;`. It promises that the function exists.

A **definition** has a body in `{ }`. It keeps that promise.

**Reading tip:** read the `.h` first. Often you need nothing else.

---

# `#include`

```cpp
// engine/platform/log.cc
#include "engine/platform/log.h"
#include <iostream>
```

- `" "` one of our own files. The path starts from the project's folder.
- `< >` a file from C++ itself, or from a library.

The compiler pastes the text of that file in this place. An **include guard** makes sure that a header is pasted only once:

```cpp
// engine/platform/log.h
#ifndef LEAGUE_ENGINE_PLATFORM_LOG_H_   // if this name is not defined yet...
#define LEAGUE_ENGINE_PLATFORM_LOG_H_   // ...define it, and read on
#endif  // LEAGUE_ENGINE_PLATFORM_LOG_H_   (the last line of the file)
```

**If you copy a header, change the name.** Other projects may use `#pragma once` instead: shorter, but not standard C++.

---

# Forward declarations

Sometimes a header only says that a type **exists**:

```cpp
// engine/script/scripts.h
struct ScriptState;
```

That is enough for a reference or a pointer. The details are in another file.

**In your own code, avoid them where you can, and use `#include`.** That is also the advice of the Google style guide.

The engine has only this one. The full `ScriptState` needs the library for Lua, which is slow to compile. This way, only the files in `engine/script` have to wait for it.

---

# `static` has three meanings

| Where | Means |
|---|---|
| in front of a function, outside a class | only for use in this file |
| inside a class | belongs to the class, not to one object |
| in front of a variable inside a function | made once, and then kept |

```cpp
// engine/services/renderer.h
static float TextWidth(const std::string& text, float scale);
```

This one is inside a class, so you can call it without having a `Renderer`: `Renderer::TextWidth("Hi", 2)`

---

<!-- _class: lead -->

# Part 5: Classes

---

# A class has private parts

```cpp
class Counter {
 public:                      // Anyone may use these.
  void Add() { ++count_; }
  int count() const { return count_; }

 private:                     // Only the class itself may use these.
  int count_ = 0;
};
```

Nobody outside can set `count_` to nonsense. They can only call `Add()`. The `_` at the end marks a private member.

A `struct` is the same thing, except that everything is public unless we say otherwise. We use `struct` for plain data.

---

# `const` after a function

```cpp
// engine/services/input.h
bool Down(const std::string& action) const;
```

There are two promises in this line:

- `const std::string&` : I will not change the **text** you gave me.
- `const` at the end: I will not change the **object** you called me on.

So asking whether a key is down can never change the `Input`.

---

# Constructors: starting up

A **constructor** has the same name as the class. It runs when an object is made.

```cpp
// engine/services/assets.cc
Assets::Assets(Renderer& r, Audio& a, std::string f)
    : renderer_(r), audio_(a), folder_(std::move(f)) {}
```

- After the `:` comes a list that gives each member its first value: `renderer_` gets `r`, `audio_` gets `a`, and so on.
- The body `{}` is empty, because there is nothing left to do.
- You can read `folder_(std::move(f))` as `folder_(f)` for now. Part 6 explains `std::move`.

`explicit` in front of a constructor means "only when I ask for it". It stops C++ from converting things silently.

---

# Destructors: cleaning up

A **destructor** has a `~` in its name. It runs automatically when the object goes away.

```cpp
// engine/platform/window.cc
Window::~Window() {
  SDL_DestroyWindow(window_);
  SDL_Quit();
}
```

You never call it yourself. When does an object go away?

```cpp
{
  Clock clock;   // Made here.
}                  // Gone here, at the closing bracket.
```

---

# `Engine::Step` or `engine_.Step()`?

```cpp
// engine/core/engine.cc
void Engine::Step() {
```

`Engine::` says that this is the body of a function from the class `Engine`.

```cpp
// tests/test_platformer.cc
engine_.Step();
```

`engine_.` **calls** the function on one particular object.

Inside a member function, other members need no prefix. If a name ends with `_`, such as `scene_`, it is a private member. Look for it in the `.h` file.

---

# Classes made of classes

```cpp
// engine/core/engine.h
Window window_;
Renderer renderer_;
Input input_;
Audio audio_;
Assets assets_;
```

An `Engine` **has** a window, a renderer, and so on. This is **composition**.

- They are made from top to bottom.
- They are destroyed from bottom to top.
- The `Engine` needs no clean-up code of its own. Each part cleans up after itself.

---

<!-- _class: lead -->

# Part 6: Ownership

---

# Who cleans up?

Windows, pictures and sounds must be given back when we have finished.

- Forget it, and the program uses more and more memory: a **leak**.
- Do it twice, and the program may crash.

The rule in this engine:

> Everything has **one owner**, and the owner cleans it up.

The constructor takes it, and the destructor gives it back. This is known as **RAII**.

---

# `std::unique_ptr`: the only owner

```cpp
// engine/core/engine.h
std::unique_ptr<Scene> scene_;
```

Read `< >` as "of": a unique pointer **of** a `Scene`.

- Use it like any pointer: `scene_->Update(...)`
- When it goes away, it deletes the scene for you.

```cpp
// samples/pong/pong.cc
if (services.input.Pressed("confirm")) {
  ChangeTo(std::make_unique<PlayScene>());
}
```

`std::make_unique<PlayScene>()` makes a new `PlayScene`, and gives you its owner.

---

# Plain pointer or `unique_ptr`?

| Type | Says |
|---|---|
| `std::unique_ptr<Texture>` | I **own** this, and I will delete it |
| `std::shared_ptr<const Sound>` | I am **one of** the owners. The last one deletes it |
| `const Texture*` | I am only **using** this. It is not mine |

In the engine's own code, a plain pointer usually means "borrowed". So you do not have to worry about deleting it.

---

# `= delete`: no copies

```cpp
// engine/platform/window.h
Window(const Window&) = delete;
Window& operator=(const Window&) = delete;
```

These lines look scary, but they only say: **a Window cannot be copied**.

Two copies would both try to close the same real window.

The opposite is `= default`: "compiler, please write the usual version for me".

---

# Copying and moving

| | Copying | Moving |
|---|---|---|
| Like | photocopying a page | handing over a key |
| Afterwards | there are two | there is one, with a new owner |
| The old variable | is unchanged | has been emptied |

Usually, C++ **copies**:

```cpp
std::string a = "hello";
std::string b = a;      // Now there are two.
```

Some things must never have two owners, so they **cannot** be copied: a `unique_ptr`, a `Window`, and in our engine also an `Entity`. A `unique_ptr` and an `Entity` can still be **moved**.

---

# `std::move`: hand it over

```cpp
// engine/core/engine.cc
scene_ = std::move(next);
```

| | `next` | `scene_` |
|---|---|---|
| before | the new level | the old level |
| after | empty (`nullptr`) | the new level |

The old level had only one owner. That owner has let go, so it is destroyed.

---

# `std::move` has a misleading name

It does **not** move anything by itself. It only gives permission:

> "I have finished with this. You may take what is inside."

Whoever receives it does the real moving.

It also has nothing to do with moving things around on the screen!

```cpp
// samples/pong/pong.cc
b.transform.position += velocity_ * dt;
```

That is how the ball moves.

---

# If you forget it

```cpp
Entity coin;
world.Spawn(coin);              // Error!
world.Spawn(std::move(coin));   // Fine.
```

The compiler says something like this:

```text
error: call to implicitly-deleted copy constructor of 'Entity'
```

Read it as: "you are trying to copy something that cannot be copied".

Ask yourself: do I want to **hand it over**? Then write `std::move`. Do I only want to **look at it**? Then use a reference, `const Entity&`.

---

# After the move: hands off

```cpp
Entity coin;
const league::EntityId id = world.Spawn(std::move(coin));
// Do not use coin any more. The world has it now.

Entity* again = world.Find(id);   // This is how to reach it.
```

The variable `coin` still exists, but you cannot rely on what is in it. The compiler will **not** warn you!

You may use the variable again after giving it a new value: `coin = Entity{};`

---

# When is it not needed?

**When it has no name.** Nobody else could be using it, so C++ moves it by itself:

```cpp
// samples/pong/pong.cc
if (services.input.Pressed("confirm")) {
  ChangeTo(std::make_unique<PlayScene>());
}
```

**When you return a local variable.** Just write `return e;`

**When a copy would work too.** Here it only saves a little time:

```cpp
// samples/pong/pong.cc
explicit TitleScene(std::string m) : message_(std::move(m)) {
```

`message_(m)` would do the same job, but copy the text first.

---

# Advanced: `&&` after a type

**You can skip this slide and the next one.** Most code never needs them.

```cpp
// engine/world/entity.h
BodyHandle(BodyHandle&& other) noexcept;
```

| Parameter | Means |
|---|---|
| `const BodyHandle& other` | I will only look at it |
| `BodyHandle&& other` | I may empty it |

This is a **move constructor**. It makes a new object out of an old one, and it is what does the real moving after a `std::move`.

`noexcept` promises that it never fails with an exception.

---

# Advanced: what moving really does

```cpp
// engine/world/world.cc
BodyHandle::BodyHandle(BodyHandle&& other) noexcept
    : id_(std::exchange(other.id_, b2_nullBodyId)) {}
```

`std::exchange(x, y)` puts `y` into `x`, and gives back the **old** `x`. So:

1. We take the other handle's body.
2. The other handle is left with "no body".

| | `other` | the new handle |
|---|---|---|
| before | body 7 | |
| after | no body | body 7 |

Without step 2, both would destroy body 7, and that is a serious mistake.

---

# Decipher this (3)

```cpp
// engine/world/world.cc
EntityId World::Spawn(Entity entity) {
  entity.id = next_id_++;
  ...
  pending_.push_back(std::move(entity));
  ...
  return pending_.back().id;
}
```

`pending_` is a `std::vector`, a list. `back()` is the last item in it.

1. Why does it say `std::move(entity)`, and not just `entity`?
2. Why does the last line not say `return entity.id;`?

---

# Answer (3)

1. An `Entity` cannot be copied. The list must take it over.
2. After the move, `entity` must not be used. So we ask for the one in the list.

In this case `entity.id` would probably still hold the right number, because moving a plain number only copies it. But a reader would have to know that. **The simple rule is safer: after `std::move`, hands off.**

---

<!-- _class: lead -->

# Part 7: The standard library

---

# `std::vector`: a list

```cpp
std::vector<int> scores = {10, 20};
scores.push_back(30);        // Add one at the end.
int first = scores[0];       // Counting starts at 0.
auto how_many = scores.size();   // 3
```

This is the one you will meet most often:

```cpp
// engine/world/world.h
std::vector<Entity> active_;
std::vector<Entity> pending_;
```

---

# Going through a list

```cpp
// engine/core/engine.cc
for (Entity& e : world.entities()) {
  e.previous = e.transform;
}
```

Read `:` as "in": for each entity `e` **in** the world.

| Code | `e` is |
|---|---|
| `for (Entity& e : list)` | the real one, which you can change |
| `for (const Entity& e : list)` | the real one, only to read |

---

# `std::map` and `std::set`

```cpp
std::map<std::string, int> ages;   // From a name to a number.
ages["Ada"] = 36;

std::set<int> keys_down;           // Only remembers what is in it.
keys_down.insert(42);
bool held = keys_down.contains(42);   // true
```

A map is like a dictionary: you look up a **key**, and find a **value**.

```cpp
// engine/script/scripts.cc
s.errors[source] = message;
```

**Careful:** `ages["Bob"]` **adds** Bob if he was not there!

---

# `auto`: work out the type yourself

```cpp
// engine/platform/clock.h
const auto now = std::chrono::steady_clock::now();
```

The variable still has a fixed type. We only let the compiler write it down.

It is used when the real type is long, or obvious, or of no interest to a reader. In many editors, you can point at `auto` to see what it stands for.

---

# Looking something up safely

```cpp
// engine/services/input.cc
const auto found = bindings_.find(action);
if (found == bindings_.end()) {
  return false;
}
```

- `find` returns an **iterator**, which marks a place in the map.
- `end()` is the place **after** the last one. Here it means "not found".

After that, use `->` as you would with a pointer:

- `found->first` is the key
- `found->second` is the value

---

# Two names at once

```cpp
// engine/services/input.cc
for (const auto& [action, keys] : bindings_)
```

Every entry in a map is a pair. The square brackets give each half a name:

- `action` is the key
- `keys` is the value

This is called a **structured binding**.

---

# `std::optional`: maybe a value

```cpp
// engine/world/entity.h
std::optional<Sprite> sprite;
std::optional<Body> body;
std::optional<Script> script;
```

Some entities have a sprite, and some do not. Always check first:

```cpp
// engine/systems/sprites.cc
if (e.sprite) {
  e.sprite->time += dt;
}
```

`*e.sprite` takes the value out, and `std::nullopt` means "empty".

---

# Lambdas: small functions without a name

```cpp
auto twice = [](int x) { return x * 2; };
int six = twice(3);
```

| Part | Means |
|---|---|
| `[ ]` | what it may use from outside |
| `( )` | its parameters |
| `{ }` | its body |

`[]` nothing · `[&]` anything around it, by reference · `[&s]` only `s`

---

# Handing a lambda to a function

```cpp
// engine/world/world.cc
std::erase_if(active_, [](const Entity& e) { return !e.alive; });
```

1. `std::erase_if` goes through the list `active_`.
2. For each entity, it asks our lambda a question.
3. If the answer is true, that entity is removed.

So: **remove everyone who is not alive.**

---

# Decipher this (4)

```cpp
// engine/services/input.cc
return std::ranges::any_of(found->second,
                           [&](int key) { return keys_down_.contains(key); });
```

`found->second` is a list of key numbers for one action, such as "jump".

1. What is the lambda's parameter?
2. Why does it need `[&]`?
3. Say the whole line in one sentence.

---

# Answer (4)

1. `key`: one key number from the list.
2. It uses `keys_down_`, which comes from outside the lambda.
3. **"Is any of this action's keys being held down?"**

`any_of` stops at the first key for which the answer is yes.

---

<!-- _class: lead -->

# Part 8: Bigger ideas

---

# Inheritance: a kind of

```cpp
// samples/pong/pong.cc
class PlayScene : public Scene {
```

"A `PlayScene` **is a kind of** `Scene`." It gets everything a `Scene` has, such as `world()` and `physics()`, and can add more.

Private parts stay hidden, even from a child class. `protected` parts can be used by the class and its children, but by nobody else.

---

# `virtual` and `override`

The engine offers an empty function, and a game fills it in:

```cpp
// engine/core/scene.h
virtual void Update(Services& /*services*/, float /*dt*/) {}
```

```cpp
// samples/pong/pong.cc
void Update(Services& services, float dt) override {
```

The engine only knows that it has **some** kind of scene:

```cpp
// engine/core/engine.cc
scene_->Update(services_, kStepTime);
```

Because `Update` is `virtual`, **Pong's** version runs.

---

# Exceptions: when things go wrong

```cpp
// engine/script/bindings.cc
throw std::runtime_error("there is no entity " + std::to_string(id) +
                         " (was it destroyed?)");
```

`throw` leaves the function at once. It leaves the one that called it too, and so on, until somebody **catches** it:

```cpp
try {
  engine.Run();
} catch (const std::exception& e) {
  LogError(e.what());      // what() is the message.
}
```

On the way out, destructors still run, so everything gets cleaned up.

---

# Casts: changing the type

```cpp
int a = 5, b = 2;
int wrong = a / b;                             // 2! Whole numbers drop the rest.
float right = static_cast<float>(a) / b;       // 2.5
```

`static_cast<float>(a)` means "turn a into a float, and I mean it".

It is long on purpose, so that you notice it.

`reinterpret_cast` is the dangerous relative. Only `physics.cc` uses it, in two small functions.

---

# Templates: fill in the type

You have already used them: `std::vector<int>`, `std::optional<Body>`.

```cpp
template <typename T>
T Larger(T a, T b) {
  return a > b ? a : b;
}

float f = Larger<float>(1.5f, 2.5f);
```

`T` stands for a type that is chosen later. The compiler makes a version for each type you use.

In the engine: `ReadField<float>(...)`, in `engine/script/script_state.h`.

---

# Functions as values

```cpp
// engine/core/engine.h
int RunGame(Config config, std::unique_ptr<Scene> (*make_first_scene)(),
            int argc, char** argv);
```

The odd part in the middle is a **function pointer**. Read it from the name outwards:

- `(*make_first_scene)` is a pointer...
- `()` ...to a function without parameters...
- `std::unique_ptr<Scene>` ...that returns a scene.

```cpp
// samples/pong/main.cc
return league::RunGame(config, pong::MakePong, argc, argv);
```

There are no `( )` after `MakePong`. We hand over the function, and do not call it.

---

# Macros

```cpp
// tests/test_math.cc
LEAGUE_CHECK(Normalize({0, 0}).x == 0);
```

`LEAGUE_CHECK` and `LEAGUE_TEST` are not normal functions. They are **macros**, made with `#define`: text that is replaced before the compiler sees it.

In this project, only the tests define macros like these. Their names begin with the project's, because a macro has no namespace. They are explained in `tests/check.h`.

To read a test, you only need to know: **it reports a failure if this is not true.**

---

<!-- _class: lead -->

# Part 9: Reading real engine code

---

# How to read a function

1. Read its **name** and its comment. Guess what it does.
2. Look at what goes **in** (the parameters) and what comes **out** (the return type).
3. Skip over early returns. They handle the special cases.
4. Find the one line that does the **main job**.
5. Look up names that you do not know, but only one level deep.

Do not try to understand every line the first time. Nobody does.

---

# The heart of the engine

```cpp
// engine/core/engine.cc
for (Entity& e : world.entities()) {
  e.previous = e.transform;
}
...
scene_->Update(services_, kStepTime);
...
scene_->physics().Step(world, kStepTime);
...
for (const Contact& contact : scene_->physics().contacts()) {
  scene_->OnContact(services_, contact);
}
...
AnimateSprites(world, kStepTime);
world.Flush();
input_.EndStep();
```

This happens 60 times a second. You can now read every line of it!

---

# The same, in words

1. For each entity, remember where it is now.
2. Let the game apply its rules. `Update` is virtual, so this is your code.
3. Let the physics move everything by one small step.
4. For each new contact, tell the game who touched whom.
5. Move the animations forward.
6. Add the new entities, and remove the dead ones.
7. Forget which keys were **just** pressed.

---

# Decipher this (5)

```cpp
// samples/pong/pong.cc
const auto push = Separation(BoxOf(b), BoxOf(paddle));
...
const bool approaching =
    velocity_.x * (paddle.transform.position.x - b.transform.position.x) >
    0;
if (!push || !approaching) {
  return;
}
...
b.transform.position += *push;
```

`Separation` returns a `std::optional<Vec2>`. `b` is the ball.

1. When is `push` empty?
2. In words, when does the function return early?
3. What does the `*` do in the last line?

---

# Answer (5)

1. When the ball and the paddle do **not** overlap.
2. If they do not touch, **or** the ball is already moving away.
3. It takes the `Vec2` out of the optional. We know it is there, because we have just checked.

**And `approaching`?** Two numbers with the same sign give a positive product. So it is true if the ball is moving towards the side that the paddle is on.

---

# Decipher this (6)

```cpp
// engine/services/assets.cc
const Texture* Assets::GetTexture(const std::string& file) {
  auto found = textures_.find(file);
  if (found == textures_.end()) {
    found =
        textures_.emplace(file, renderer_.LoadTexture(folder_ + "/" + file))
            .first;
  }
  return found->second.get();
}
```

`textures_` is a `std::map<std::string, std::unique_ptr<Texture>>`.

1. What happens the first time you ask for "tiles.png"?
2. And the second time?
3. Who owns the picture: `Assets`, or the caller?

---

# Answer (6)

1. It is not in the map, so it is loaded and added. (`emplace` adds an entry, and `.first` is the place where it went.)
2. It is found at once, and nothing is loaded. This is called **caching**.
3. **`Assets`** owns it, through the `unique_ptr` in the map. The caller gets a plain pointer from `.get()`, and only borrows it.

With text, `+` joins the pieces: `folder_ + "/" + file` is the whole path.

---

<!-- _class: lead -->

# Part 10: Build systems

---

# From source code to a program

```text
pong.cc    --compile-->  pong.o    --+
main.cc    --compile-->  main.o    --+--link-->  pong
engine.cc  --compile-->  engine.o  --+
```

There are two steps:

1. **Compiling** turns each `.cc` file into machine code, called an **object file**. Every `.cc` file is compiled on its own.
2. **Linking** joins the object files and libraries into one program.

Headers are not compiled on their own. They are pasted into the `.cc` files that include them.

---

# Doing it by hand

A program with two source files:

```bash
clang++ -std=c++20 -c greet.cc -o greet.o
clang++ -std=c++20 -c main.cc -o main.o
clang++ greet.o main.o -o hello
```

- `-c` means "only compile, do not link".
- `-o` gives the name of the result.
- `-std=c++20` chooses the version of C++.

Now imagine this for our engine, with more than twenty files of our own, and hundreds more in the libraries!

---

# What a build system does

It knows which file is made from which others. So it can:

- run all the commands for you, in the right order
- do several at once
- repeat **only** what is needed after a change

| You change | It compiles again |
|---|---|
| `pong.cc` | that one file, and then links the programs that use it |
| `vec2.h` | every `.cc` file that includes it, even through another header |

That is one more reason to include only what you need.

---

# Which step complained?

| Error | From | Look for |
|---|---|---|
| `'engine/math/vec3.h' file not found` | the compiler | a wrong path in an `#include` |
| `expected ';'` | the compiler | a mistake in that file |
| `undefined symbol: Engine::Step()` | the linker | a function that was promised, but has no body |
| `duplicate symbol` | the linker | the same function defined in two files |

The compiler sees one file at a time, so it believes every declaration. Only the **linker** finds out that a body is missing.

A common cause: you wrote a new `.cc` file, but did not add it to the build.

---

# Libraries

A **library** is compiled code without a `main`, for other programs to use.

| Kind | What happens |
|---|---|
| **static** | the code is copied into your program |
| **shared** (or dynamic) | a separate file, found when the program starts |
| **header-only** | there is nothing to link, because it is all in the headers |

In this project:

- SDL, Box2D, Lua and our own engine are **static**. The finished program needs none of them installed.
- sol2 is **header-only**.

---

# Debug and release

The same code can be built in two ways:

| | Debug | Release |
|---|---|---|
| Speed | slower | fast |
| A debugger can follow each line | yes | hardly |
| Checks for memory mistakes (in this project) | yes | no |
| Folder | `build` | `build-release` |

The checks come from **sanitizers**. If you use memory in a wrong way, they stop the program and show you the line.

**Use debug while you work.** Use release to measure speed, or to play.

---

<!-- _class: lead -->

# Part 11: CMake

---

# CMake writes the build for you

Every computer has its own compiler and tools. **CMake** reads one description, and makes a build that fits yours.

```text
CMakeLists.txt  --configure-->  build.ninja  --build-->  pong
   (you)            CMake         (a plan)     Ninja    (a program)
```

- CMake does not compile anything itself. It makes the plan.
- **Ninja** carries out the plan.
- You never edit the plan. If something is wrong, change `CMakeLists.txt`.

---

# The three commands

```bash
cmake --preset debug            # 1. Configure: make the plan.
cmake --build --preset debug    # 2. Build: carry it out.
ctest --preset debug            # 3. Run the tests.
```

- The first configure downloads the libraries, so you need the internet.
- After changing a `.cc` or `.h` file, only step 2 is needed.
- After changing `CMakeLists.txt`, step 2 is enough too. It notices, and configures again.

Then play:

```bash
./build/pong
```

---

# A small, complete example

```cmake
cmake_minimum_required(VERSION 3.25)
project(Hello LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(hello main.cc greet.cc)
```

1. The oldest CMake that will do.
2. The project's name, and its language. `CXX` is CMake's word for C++.
3. Use C++20, and refuse anything older.
4. Make a program called `hello` from these two files.

---

# How to read CMake

Everything is a command: `name(words separated by spaces)`

```cmake
# CMakeLists.txt
set(CMAKE_CXX_STANDARD 20)
```

| You see | Read it as |
|---|---|
| `# text` | a comment |
| `set(NAME value)` | store a value |
| `${NAME}` | the value of NAME |
| `ON` / `OFF` | true / false |
| `if(APPLE)` ... `endif()` | only on a Mac |

There are no commas, and no semicolons at the end.

---

# Targets: the things you build

```cmake
# CMakeLists.txt
add_library(engine STATIC
```

```cmake
# CMakeLists.txt
add_executable(pong samples/pong/main.cc samples/pong/pong.cc)
```

A **target** is something to be made. Our main ones:

| Target | Kind |
|---|---|
| `engine` | a static library |
| `pong`, `platformer` | programs |
| `engine_tests` | a program that runs the tests |

---

# Connecting targets

```cmake
# CMakeLists.txt
target_link_libraries(pong PRIVATE engine)
```

"To build `pong`, use `engine`." CMake then builds the engine first, finds its headers, and links it in.

```cmake
# CMakeLists.txt
target_include_directories(engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
```

"Look for headers from this folder." It is the one with `CMakeLists.txt` in it. That is why we can write `#include "engine/math/vec2.h"`.

---

# `PRIVATE`, `PUBLIC`, `INTERFACE`

They answer the question: who needs this?

| Word | Me | Those who use me |
|---|---|---|
| `PRIVATE` | yes | no |
| `PUBLIC` | yes | yes |
| `INTERFACE` | no | yes |

```cmake
# CMakeLists.txt
target_link_libraries(engine PUBLIC box2d SDL3::SDL3 PRIVATE sol2_headers PUBLIC project_options)
```

Our headers include Box2D and SDL, so games need them too: `PUBLIC`. sol2 is only for the engine's own files: `PRIVATE`.

---

# Where the libraries come from

```cmake
# cmake/Dependencies.cmake
FetchContent_Declare(box2d
    GIT_REPOSITORY https://github.com/erincatto/box2d.git
    GIT_TAG v3.2.0 GIT_SHALLOW TRUE SYSTEM)
```

`FetchContent` downloads a library, and builds it together with our code.

- `GIT_TAG` is the exact version. Everybody in the class gets the same one.
- The files go into `build/_deps`. Have a look, but do not change them.

`CMakeLists.txt` reads this file with `include(cmake/Dependencies.cmake)`.

---

# Presets: settings with a name

```json
{
  "name": "debug",
  "displayName": "Debug: slower, finds memory errors",
  "generator": "Ninja",
  "binaryDir": "${sourceDir}/build",
  "cacheVariables": { "CMAKE_BUILD_TYPE": "Debug", "ENGINE_SANITIZE": "ON" }
}
```

This is from `CMakePresets.json`. Without it, you would have to type:

```bash
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Debug -DENGINE_SANITIZE=ON
```

`-B` is the build folder, and `-D` sets a value.

---

# Adding a file

You have written `engine/systems/particles.cc`. Add it to the list:

```cmake
add_library(engine STATIC
    ...
    engine/systems/sprites.cc
    engine/systems/particles.cc      # New!
    ...
```

Then build as usual.

- Forget this, and you will probably see `undefined symbol` from the linker.
- Headers do not need to be on the list. They are found through `#include`.

---

# Adding your own game

Copy the folder `samples/starter`, call it `samples/mygame`, and add this to `CMakeLists.txt`:

```cmake
add_executable(mygame samples/mygame/main.cc)
target_link_libraries(mygame PRIVATE engine)
target_compile_definitions(mygame PRIVATE
    GAME_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}/samples/mygame")
```

Then:

```bash
cmake --build --preset debug
./build/mygame
```

The last command in the first box gives your code the word `GAME_FOLDER`, which tells it where its pictures and sounds are.

---

# When the build goes wrong

1. Read the **first** error, not the last.
2. Ask which step failed: configuring, compiling, or linking?
3. Check that a new `.cc` file is on the list in `CMakeLists.txt`.
4. If nothing makes sense, configure from the beginning:

```bash
cmake --fresh --preset debug
```

The `build` folder contains only things that can be made again. You may delete it, but then the libraries are downloaded again.

Never put your own files in it, and never commit it to Git.

---

# Decipher this (7)

```cmake
# CMakeLists.txt
if(MSVC)
    target_compile_options(project_options INTERFACE /W4 /permissive- /bigobj)
else()
    target_compile_options(project_options INTERFACE -Wall -Wextra -Wpedantic -Wshadow)
```

`MSVC` is Microsoft's compiler. `project_options` contains no code.

1. Why are there two versions?
2. What does `INTERFACE` mean here?
3. `-Wall` asks for many warnings. Why would you want them?

---

# Answer (7)

1. Microsoft's compiler writes its options differently.
2. `project_options` has nothing to compile itself. The options are for everyone who **uses** it, such as `engine`.
3. A warning says: "this is allowed, but are you sure?" It often points at a real mistake.

This is a good pattern. The options are written once, and the engine, the games and the tests all get them.

---

<!-- _class: lead -->

# Part 12: Cheat sheet

---

# Symbols

| You see | Read it as |
|---|---|
| `a.b` | the b of a |
| `p->b` | the b of the thing p points to |
| `A::b` | the b inside A |
| `T& x` / `const T& x` | another name for something / only to read |
| `T* p` | a pointer, which may be null |
| `*p` / `&x` | the thing at p / the address of x |
| `Name<T>` | a Name of T |
| `c ? a : b` | if c, then a, otherwise b |
| `[&](int x) { ... }` | a small function without a name |
| `~Name()` | clean-up code |

---

# Words

| You see | Read it as |
|---|---|
| `const` / `constexpr` | will not change / known when compiling |
| `auto` | compiler, work out the type |
| `void` | gives nothing back |
| `nullptr` / `std::nullopt` | nothing here |
| `virtual` / `override` | a child may replace this / I am replacing it |
| `explicit` | no silent conversions |
| `inline` | may be repeated in several files |
| `= delete` / `= default` | not allowed / the usual version, please |
| `std::move(x)` | you may take x, I have finished with it |
| `T&& x` | a T that may be emptied |

---

# Build words

| You see | Read it as |
|---|---|
| compile / link | translate one file / join the pieces |
| object file (`.o`) | one translated `.cc` file |
| configure | let CMake make the plan |
| target | something to be built |
| `add_executable` / `add_library` | make a program / make a library |
| `target_link_libraries(a PRIVATE b)` | a uses b |
| `target_include_directories` | where to look for headers |
| `FetchContent` | download a library |
| preset | settings with a name |

---

# When the compiler complains

Read the **first** error. It names the file and the line.

| Message contains | Usually means |
|---|---|
| `expected ';'` | a missing `;`, often on the line **before** |
| `undeclared identifier` | a spelling mistake, or a missing `#include` or `using` |
| `no matching function` | the wrong number or type of arguments |
| `deleted copy constructor` | you copied something that cannot be copied. Do you need `std::move`, or a `&`? |
| `undefined symbol` or `undefined reference` | it was declared, but there is no body |

The exact words differ a little from compiler to compiler.

---

# Where to go next

Read the files in this order:

1. `engine/math/vec2.h`
2. `engine/math/shapes.h`
3. `engine/platform/window.h`, then `window.cc`
4. `samples/pong/pong.cc`
5. `engine/core/engine.cc`

The README has the full reading order, and a table that shows where each idea is explained.

**Best of all:** change a number in `pong.cc`, build it, and see what happens.
