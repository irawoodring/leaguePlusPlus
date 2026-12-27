# Assignment 1: New rules for Pong

You will change three rules of Pong. All of your work is in one file,
`samples/pong/pong.cpp`.

**You will learn** to find your way in code that somebody else wrote. That is what
programmers do for most of the day.

## Before you begin

1. Build and play Pong.
2. Read `pong.cpp`. Do not try to understand every line. Find the answers to these
   questions:
   - Where is the ball moved?
   - Where does the ball bounce off a paddle?
   - What happens when somebody scores?
3. Run the tests, and see them fail:

   ```bash
   cmake --build --preset debug --target assignment1
   ```

   One of them passes already. It is there to make sure that task 3 does not break
   something.

## Task 1: a shorter game

The first to reach **3** points wins, instead of 5.

This is a very small change. It is here so that you can practise the whole routine:
change, build, test, play.

## Task 2: a colourful ball

When a paddle hits the ball, the ball takes the colour of that paddle. When somebody
scores, the new ball is **white** again.

<details>
<summary>Hint 1</summary>

The colour of a block is in `sprite->tint`. Look at `makeBlock()`.
</details>

<details>
<summary>Hint 2</summary>

One function has both the ball and the paddle as parameters. The hit is certain only
after its first `return`.
</details>

## Task 3: help the loser

Whoever loses a point gets a paddle that is **0.4 metres longer**. The other paddle
stays the same. A new game begins with normal paddles.

Then play, let the computer score, and move your paddle all the way up. Something is
wrong! Part of it leaves the court. **Mend this too:** a paddle of any length must
stop exactly at the wall.

<details>
<summary>Hint 1</summary>

The height of a paddle is `sprite->size.y`. `playerScored` tells you who won the
point, and so also who lost it.
</details>

<details>
<summary>Hint 2</summary>

Look at the number 1 in `movePaddle()`. Where does it come from? A number like that,
without a name or an explanation, is called a **magic number**. It was right, but
only for as long as nobody changed the paddles.
</details>

## Rules

- `start()` must still spawn the player, the computer and the ball **last, and in that
  order**. The tests find them that way. If you add something new, spawn it earlier.
- Give a name to each new number, like the ones at the top of the file.
- If your change makes a comment wrong, change the comment too.

## Questions

Answer in your own words, in one or two sentences each.

1. In `movePaddle()`, the parameter is `Entity& paddle`. What would happen in the game
   if somebody wrote `float y` instead of `float& y` on the first line?
2. Why does a new game start with normal paddles, although you never wrote any code to
   make them shorter again?
3. `hitPaddle()` checks whether the ball is `approaching`. What could go wrong without
   that?

## Going further

These have no tests.

- Let a second player control the right paddle. You will need `input.bind()`.
- Let the ball leave a trail of small squares that fade away.
- Add a second ball after the tenth hit.
