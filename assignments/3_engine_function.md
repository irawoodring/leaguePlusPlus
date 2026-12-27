# Assignment 3: A new engine function

The platformer shows how many coins you have, but not how many are left. To find out, a
script needs a function that does not exist yet:

```lua
local coins = world.count("coin")
```

You will write it, in the engine itself.

**You will learn** how a C++ class is divided over two files, and how Lua reaches C++.

## Before you begin

Read these, and look for `findTag` in each of them. It has already made the journey that
your function is about to make.

1. `engine/world/world.hpp`: the class. Read the part called "WHY WAIT?" twice.
2. `engine/world/world.cpp`: the code of its functions.
3. `engine/script/bindings.cpp`: the functions that Lua can use.

To test your work:

```bash
cmake --build --preset debug --target assignment3
```

## Task 1: count in C++

Add a function to the class `World` that returns how many entities have a certain tag.
You choose its name, its parameter and its return type.

- An entity that has been **destroyed** does not count, even if it has not been removed
  yet.
- An entity that has just been **spawned** does count, even if it is still waiting.
- If nothing has the tag, the answer is 0.

Counting does not change the world, so make it a `const` function.

<details>
<summary>Hint 1</summary>

Write the declaration in `world.hpp`, with a comment above it, and the code in
`world.cpp`. In the `.cpp` file, the name begins with `World::`.
</details>

<details>
<summary>Hint 2</summary>

`findTag()` is almost what you need, but it stops at the first one it finds. In a
`const` function, you may only look at the lists. So a pointer to one is a
`const std::vector<Entity>*`, and an entity in it is a `const Entity&`.
</details>

## Task 2: offer it to Lua

Add `world.count` to `bindWorld()` in `bindings.cpp`. This is a single line, or two with
a good comment.

The brackets can look strange at first: `[&s](const std::string& tag)`. The slide "Lambdas:
small functions without a name" in the [slides](../docs/cpp_slides.md) explains them.

## Task 3: use it

Show the coins that are left in the platformer. In `scripts/player.lua`, set the slot
`"left"` to the text `Left` and the number, for example `Left 8`. It must be right as soon
as a level begins, and after every coin.

<details>
<summary>Hint</summary>

One function already updates the score at both of those moments.
</details>

## Task 4: document it

A function that nobody knows about is of little use. Add it to the Lua reference in
`README.md`.

## Questions

Answer in your own words, in one or two sentences each.

1. When the player takes a coin, `player.lua` calls `world.destroy` first, and updates the
   score afterwards, in the same step. The coin is still in the list at that moment. Why
   does your function give the right number anyway?
2. What does the compiler say if you forget the `const` in the `.cpp` file, but not in the
   header? Try it.
3. Your function looks at every entity. When would that be a problem, and when does it not
   matter?

## Going further

These have no tests.

- Add tests for your function to `tests/test_world.cpp`. What would you check?
- Open the flag only when all of the coins have been taken.
- Add `world.find_all(tag)`, which returns a table with all of the ids.
