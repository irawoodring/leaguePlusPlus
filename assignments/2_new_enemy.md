# Assignment 2: A new enemy

You will add a bat to the platformer. It flies back and forth, hurts the player, and
can be squashed. You need no C++ at all, only Lua.

**You will learn** how a game is made of data and small scripts, and how a script
remembers things.

## Before you begin

1. Play the platformer. While it runs, change `speed` in
   `samples/platformer/scripts/slime.lua`, and save.
2. Read these files, all in `samples/platformer`:
   - `prefabs.lua`: find the slime and the moving platform
   - `scripts/slime.lua` and `scripts/platform.lua`
   - `on_contact` in `scripts/player.lua`
3. Have the [Lua reference](../README.md#lua-reference) at hand.

To test your work:

```bash
cmake --build --preset debug --target assignment2
```

## Task 1: a bat that hangs in the air

Add a prefab called `bat` to `prefabs.lua`, with the tag `"bat"` and a script called
`"bat"`. Then make the file `scripts/bat.lua`, with an empty script in it:

```lua
local Bat = {}

return Bat
```

Put a bat into a level, and look at it. Saving a script takes effect at once, but after
a change to a prefab or a level, press R.

There is no picture of a bat. You can use the slime's, and give it another colour with
`tint = { red, green, blue }`. Or draw your own!

<details>
<summary>Hint</summary>

If your bat falls down, look at the body's `type`. Which of the three kinds moves only
as its script says?
</details>

## Task 2: flying

Let the bat fly from side to side around the place where it was put, and bob up and
down on the way.

- To each side: at least 1 metre, and at most 3.
- Up and down: at least 0.3 metres between its highest and its lowest point, and never
  more than 1.5 metres from where it began.
- After a long time, it must still be in the same area.

<details>
<summary>Hint 1</summary>

`platform.lua` already moves from side to side. What does it remember in `start`, and
why?
</details>

<details>
<summary>Hint 2</summary>

You can bob in the same way as you fly from side to side, with a second direction. For
a smoother movement, add up the time in `self.time`, and use `math.sin(self.time)`,
which goes gently up and down between -1 and 1.
</details>

## Task 3: danger

- Touching the bat from the side costs a life, just like a slime.
- Landing on top of it squashes it, and the player bounces.

<details>
<summary>Hint</summary>

The code for this already exists. Do not copy it. Let it work for both enemies.
</details>

## Task 4: a place to live

Put at least one bat into one of the levels. Remember that every symbol needs an entry
in the `legend`.

The levels must still be possible to finish. A robot checks the first two when you run:

```bash
ctest --preset debug
```

It is not a clever robot. If it cannot get past your bat, find a better place for it.

## Questions

Answer in your own words, in one or two sentences each.

1. What is the difference between a value in `Bat`, such as `Bat.speed`, and one in
   `self`, such as `self.direction`? What would happen with two bats if you kept the
   direction in `Bat`?
2. In `on_contact`, what does `ny > 0.5` mean?
3. Make a spelling mistake in `bat.lua` while the game is running, and save. What
   happens to the bat, and what happens to the rest of the game?

## Going further

These have no tests.

- Let the bat fly towards the player when they come close. `world.find("player")` gives
  you their id.
- Let it drop something from time to time.
- Make a level 4 of your own, with a flag at the end of level 3 that leads to it.
