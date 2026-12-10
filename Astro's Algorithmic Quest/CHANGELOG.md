# Changelog

## v2.1 - one-file edition (December 2026)

- **The whole game is one file, `main.cpp`**, split into 13 clearly marked parts.
  Build it with `g++ main.cpp -o astro_quest`, or press Build and Run in any IDE.
- **The main world is built into `main.cpp`**, so no other files are needed.
  The `worlds` folder is optional; type `built-in` in EXTRAS to switch back to the built-in world.
- **First-start display check:** one question turns colors off on terminals that cannot show them.
- **Settings are remembered** in `astro_settings.txt` (colors, animations).
- A missing world file no longer stops the game; it falls back to the built-in world.
- The Makefile was removed (one file does not need it).

## v2.0 - Astro's Algorithmic Quest (December 2026)

Updated version of *Astro's Space Rescue*, the 7-level Algorithms Lab project.
Made by Nafees Munsarim.

### Bugs fixed
- **Pilot names can contain spaces.** All keyboard input now goes through `getline`, so
  "Nafees Munsarim" is one name (before, `cin >>` kept only the first word).
- **The Hall of Fame is really saved now.** Scores are written to `hall_of_fame.txt` after every
  mission *and read back* the next time. Before, the game always re-read the world file, so saved
  scores never came back. The full save path is printed so the file is easy to find.
- **Your rank is no longer stuck around #5-6.** In the old version every level except the door was
  solved automatically, so everyone got almost the same score (418, rank #6 of 8). Now every level
  depends on your own moves, the starting rivals were rebalanced, and saved scores become new rivals.
- Hall of Fame lines that are broken are skipped instead of breaking the whole list.
- World files saved by Notepad with a UTF-8 "BOM" are read correctly.
- Fixed-size arrays on the stack (up to about 360 KB in the Hall of Fame) were replaced by vectors.
- `bits/stdc++.h` was replaced by standard headers, so the game also builds with clang (macOS) and MSVC.
- Every level now prints its points, also when it ends early.

### New
- **Interactive levels:** you fly the route, guess the code, walk the maze, load the cargo, decode the
  signal and build the network. The Mission Computer then shows the optimal answer and grades you.
- **Level 7 - Firewall Hack (binary search)** and **Level 8 - Launch Sequence (topological sort, Kahn)**.
  World files may add `[FIREWALL]` and `[LAUNCH]` sections; old world files use built-in defaults.
- PERFECT bonuses, 9 badges, rank titles and a mission report.
- Hacker-style interface: neon colors, a "decrypting" title animation, typed text, a launch countdown.
- New menu: practice mode, extras (decode demo, change world, reset Hall of Fame), how to play,
  settings (colors / animations) and credits.
- Command-line options: a world file name, `--no-color`, `--fast`, `--seed=N`.
- `tools/compare.cpp` now also compares binary vs linear search and Kahn vs DFS vs brute force.
- `GAME_MANUAL.txt` explains how to play and how every algorithm works.

### Restructured
- One file per level plus `ui.cpp`, `world.cpp`, `hall_of_fame.cpp` and `main.cpp`,
  sharing a single header `game.h`.
- New main world `worlds/astro_world.txt`; all original lab test worlds are kept in `worlds/`.
