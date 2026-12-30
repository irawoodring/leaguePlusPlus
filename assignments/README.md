# Assignments

Each assignment changes a different part of the project, and each is a little
deeper than the one before.

| | Assignment | You work with | You practise |
|---|---|---|---|
| 1 | [New rules for Pong](1_pong_rules.md) | One C++ file | Variables, references, and finding your way in code by somebody else |
| 2 | [A new enemy](2_new_enemy.md) | Lua | Data, scripts, state, and testing by playing |
| 3 | [A new engine function](3_engine_function.md) | The engine, and Lua | Header and source files, loops, `const`, and joining two languages |

Before the first one, [set up your computer](../docs/setup.md), and play both
games.

## Testing your work

Every assignment has tests. This builds your code, and then tests it:

```bash
cmake --build --preset debug --target assignment1
```

Use `assignment2` and `assignment3` for the others. At the beginning, most of the
tests fail. That is normal: they describe what you still have to do. A failure
looks like this:

```text
test_assignment1.cc:144: failed: std::max(lost_by_player, lost_by_computer) == 3
FAIL  Assignment1.TheFirstToThreePointsWins
```

The first line tells you where to look. The tests are short, and full of comments,
so open the file and read what was expected. When something fails, Ninja also says
`build stopped`. That only means that the tests did not pass.

If you see **no tests at all**, but an error with the name of one of your files,
then your code has not been compiled. Mend that first.

Your changes must not break anything else, so run the engine's own tests too:

```bash
ctest --preset debug
```

## Good habits

- **Do one task at a time.** Build and test after each of them.
- **Commit to Git whenever something works.** Then you can always go back.
- **Play the game.** Tests cannot tell you whether it is fun.
- **Look inside.** Press F2 to pause a game, and click something. You see its speed, what
  it is standing on, and what its script remembers. F3 moves on by one step.
- **Write code and comments** in the same style as the rest of the project. The
  [README](../README.md#how-the-code-is-written) describes it.
- **Do not change the tests.** Your work is marked with the original ones.

## Notes for teachers

- Everything in the `assignments/tests` folder is public, and students can edit
  their copy. Put the original folder back before you mark their work.
- A fork of a public repository is public as well, so classmates can see each
  other's work. Ask students to use a private repository instead.
- The tests do not check everything. Each assignment ends with questions to answer
  in words, which show whether somebody understands their own code.
- CTest does not run these tests, so they never make the GitHub workflow fail.
