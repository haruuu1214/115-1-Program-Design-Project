# Snake Odyssey

A Snake game in C with [raylib](https://www.raylib.com/). Choose the size of
your map and lead a hungry snake through five worlds, each one faster and
trickier than the last. It runs in the browser.

- **Play it on itch.io:** _TODO: link_
- **10-minute code walkthrough:** _TODO: link_
- **1-minute gameplay showcase:** _TODO: link_

## How to play

Enter a map width (5-40) and length (5-30), then press Enter. Eat enough food to
clear a level. Hitting a wall, an obstacle, yourself or the rival costs a life;
without lives the game is over. Clear all five levels to win.

| Key | Action |
| --- | --- |
| `W` `A` `S` `D` or arrow keys | Turn |
| Swipe / drag | Turn (touch screen or mouse) |
| `P` or `Esc` | Pause |
| `M` or the button in the top right corner | Sound on / off |
| `Enter` | Start / continue |
| `Y` / `N` | New game / quit at the end |

### Food and boosters

Everything edible makes the snake one segment longer and counts towards the goal.

| Food | Effect |
| --- | --- |
| Red apple | 10 points |
| Golden apple | 50 points, disappears after a while |
| Mystery box | 20 points and one random booster, disappears after a while |

Points are multiplied by the level and by your combo (eat quickly, up to x5).

| Booster | Effect |
| --- | --- |
| Speed Booster | 6 seconds of higher speed, worth double points |
| Size Reducer | Removes three segments |
| Extra Life | Survive one more crash (at most 5 lives) |

### Levels

| Level | New challenge |
| --- | --- |
| 1 Green Meadow | A few obstacles |
| 2 Dusty Desert | Faster, more obstacles |
| 3 Frozen Cave | A pair of portals |
| 4 Lava Field | A rival snake that hunts your apples (maps of 100+ cells) |
| 5 The Void | Highest speed, portals and the rival together |

Trap the rival so it cannot move and you earn a large bonus.

## Build and run

You need Windows with [MSYS2](https://www.msys2.org/) MinGW-w64
(`mingw32-make` in the PATH). Then download **raylib 6.2** from its
[release page](https://github.com/raysan5/raylib/releases/tag/6.2) and unpack it
so that this folder exists:

```
deps/raylib-web/     from raylib-6.2_webassembly.zip   (include/ and lib/)
```

| Command | Result |
| --- | --- |
| `mingw32-make` | Builds the game in `build/web/` |
| `mingw32-make run` | Builds it and serves it on <http://localhost:8000> |
| `mingw32-make clean` | Deletes the build folder |

You also need Emscripten:

```
git clone https://github.com/emscripten-core/emsdk deps/emsdk
cd deps/emsdk
python emsdk.py install latest
python emsdk.py activate latest
```

A browser does not run the game from a file, so use `mingw32-make run` and open
<http://localhost:8000>. Press Ctrl+C to stop the server.
For itch.io, zip the *contents* of `build/web`, choose "HTML" as the kind of
project and set the size to 960 x 720.

## Architecture

```
main.c      starts the program, runs one frame at a time
app.c       current screen, input, connects events to sound and effects
  |-- game.c      ALL RULES: levels, food, boosters, collisions, rival
  |     |-- map.c      2D grid, fair random obstacles and portals
  |     |-- snake.c    snake as a doubly linked list
  |     '-- path.c     breadth-first search for the rival
  |-- input.c     keys pressed since the last frame
  |-- screens.c   menus and message boxes
  |-- render.c    board, snakes, status bar
  |-- effects.c   particles, floating texts, screen shake
  '-- audio.c     calculates all sounds and the music
config.h    all numbers worth tuning
```

- **Map:** `map_create()` allocates an array of row pointers and each row with
  `malloc`/`calloc`; `map_destroy()` frees them. Positions come from `rand()`.
  Each obstacle is tested with a flood fill and only kept if every open cell can
  be reached and has at least two open neighbours, so food is never unreachable.
- **Snake:** each step adds a new head and removes the tail; growing means
  keeping the tail once.
- **Boosters:** eating a mystery box calls
  `game_apply_booster(game, rand() % BOOSTER_COUNT, pos)`. After a crash with a
  life left, the snake restarts in the middle and grows back to its old length.
- **Rival:** a breadth-first search finds the shortest way to the apple around
  obstacles and both snakes.
- **No global variables:** all state is in the `App` and `Game` structs and is
  passed by pointer.
- **Rules without graphics:** `game.c` knows nothing about raylib. It reports
  events ("ate apple", "lost life") that `app.c` turns into sound and particles.

## Division of labor

| Student ID | Contribution (parts worked on) |
| --- | --- |
| F74134710 | Collaborate with Claude |

## Use of AI tools

| Part | Who did what |
| --- | --- |
| Leaderboard (`leaderboard.c/.h`, its screen in `screens.c`, its use in `app.c`) | I added this part to the project myself. |
| Others | Made by me and Claude together. Claude wrote the code from the assignment and my requests; I decided what to change or remove, reported problems and applied some of the fixes (mouse input in `app.c` and `web/shell.html`). |
| This README | Drafted by Claude at my request. |

## Libraries

raylib 6.2 (zlib license) and Emscripten. There are no
external images, fonts or sounds: graphics are drawn from shapes with raylib's
built-in font, and sounds are calculated in `audio.c`.
