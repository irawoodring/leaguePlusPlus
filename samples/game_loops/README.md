# Game loop samples

Six small programs. Each draws one bouncing ball with SDL3. Only the loop changes from one program to the next, so you can compare how each loop handles time.

| Program | Loop type | Key idea |
|---|---|---|
| `loop1_variable` | 1. Variable timestep | The update uses the real frame time dt. |
| `loop2_clamped` | 2. Clamped variable | dt is capped at 50 ms, so a long stall runs in slow motion. |
| `loop3_fixed_one` | 3. Fixed, one update per frame | Each update is exactly 1/60 s. A late frame slows the game. |
| `loop4_accumulator` | 4. Fixed with accumulator | Whole steps become updates, and alpha blends the drawing. |
| `loop5_event_driven` | 5. Event-driven | The thread sleeps until a 60 Hz timer sends an event. |
| `loop6_threads` | 6. Decoupled threads | One thread updates at a fixed step. The main thread draws the latest snapshot. |

`common.h` holds the shared ball, update, draw, and window code.

## Build and run

From the repo root, with the release preset:

    cmake --preset release
    cmake --build --preset release
    ./build-release/loop4_accumulator

Press Escape or close the window to quit.

## Things to try

- In `loop1_variable.cc`, add `SDL_Delay(100);` inside the loop. Watch the ball jump.
- In `loop2_clamped.cc`, make the delay longer than `kMaxDt`. The ball slows down but does not jump.
- In `loop3_fixed_one.cc`, add a delay. The whole ball slows down.
- In `loop4_accumulator.cc`, print `accumulator` and the number of updates each frame.
