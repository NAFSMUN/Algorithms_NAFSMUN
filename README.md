# Astro's Algorithmic Quest

**A hacker-themed space-rescue game for the terminal, written in C++.**
Fly, hack and rescue your way through 8 levels, each built on a classic algorithm.
You make the moves first. Then the ship's *Mission Computer* runs the real algorithm,
shows the perfect answer and grades you.

![Title decrypt animation](docs/screenshots/title_decrypt.gif)

## Features

- **8 interactive levels + a Hall of Fame**, each powered by a different algorithm
- **You play, the algorithm answers.** Match the optimal answer to earn PERFECT bonuses and badges
- **Hacker-terminal style:** neon ANSI colors, a "decrypting" title, typed-out story text, a launch countdown
- **Persistent Hall of Fame** saved to `hall_of_fame.txt`, with pilot names that may contain spaces
- **Custom worlds:** every level reads its data from a plain-text world file, so you can design your own galaxy
- **Benchmark tool** (`tools/compare.cpp`) that tests each algorithm against its alternatives
- **One file:** the whole game is a single `main.cpp`. Compile it and play; the main world is built in
- **Standard C++ only:** no external libraries; builds with g++ (MinGW on Windows) or clang, C++11 and newer

## The levels

| # | Level | What you do | Algorithm |
|---|-------|-------------|-----------|
| 1 | Space Flight | Choose every jump of your route; gravity boosts give fuel back | Bellman-Ford (negative weights + cycle detection) |
| 2 | Airlock Door | Crack the door code in 3 tries | Longest Common Subsequence (dynamic programming) |
| 3 | Rescue Maze | Walk to the crew with W A S D before your oxygen runs out | Breadth-First Search |
| 4 | Cargo Bay | Load materials (even partly) into a limited bay | Fractional Knapsack (greedy + merge sort) |
| 5 | Signal Home | Decode a Huffman-encoded word by hand | Huffman Coding |
| 6 | Network Rebuild | Pick links to reconnect every station | Kruskal's MST + Disjoint Set Union |
| 7 | Firewall Hack *(new)* | Find the secret port from higher/lower clues | Binary Search |
| 8 | Launch Sequence *(new)* | Start the ship's systems in a safe order | Topological Sort (Kahn's algorithm) |
| - | Hall of Fame | See where you rank among all pilots | Merge Sort (stable, fair ties) |

## Quick start

The whole game is one file, `main.cpp`. Compile it and play:

```bash
g++ main.cpp -o astro_quest
./astro_quest              # Windows: astro_quest.exe
```

Or open `main.cpp` in any C++ IDE (NetBeans, Code::Blocks, Dev-C++, VS Code) and press **Build and Run**.
No other files are needed because the main world is built into `main.cpp`. The `worlds` folder only adds
extra worlds; keep it next to the game to use them.
Optional arguments: a world file name (`./astro_quest test_world_1`), `--no-color`, `--fast`, `--seed=N`.

The full guide is in **[GAME_MANUAL.txt](GAME_MANUAL.txt)**: controls, scoring, every algorithm explained
step by step with small examples, and the world-file format.

## Screenshots

| Main menu | Rescue maze (BFS) |
|---|---|
| ![Main menu](docs/screenshots/main_menu.png) | ![Rescue maze](docs/screenshots/level3_maze.png) |

| Firewall hack (binary search) | Mission report + Hall of Fame |
|---|---|
| ![Firewall hack](docs/screenshots/level7_firewall.png) | ![Mission report](docs/screenshots/mission_report.png) |

## Project structure

```
main.cpp              the whole game, in 13 clearly marked parts:
                        1  settings and the list of all functions
                        2  screen + input helpers     3  world files + built-in world
                        4-11  one part per level      12  Hall of Fame
                        13  menus, the mission and main()
worlds/               optional extra worlds: the original lab worlds and test worlds
tools/compare.cpp     separate benchmark program (+ compare_output.txt)
docs/screenshots/
GAME_MANUAL.txt       how to play + how every algorithm works
CHANGELOG.md
```

## What the benchmarks show

Highlights from [`tools/compare_output.txt`](tools/compare_output.txt) (timings depend on the machine):

- **Bellman-Ford vs greedy and Dijkstra:** on 1000 random maps with negative routes, greedy found the cheapest
  route about 20% of the time and Dijkstra about 80%. Bellman-Ford was always right and also detects fuel loops.
- **LCS:** brute force needed about half a second for a 24-letter code; dynamic programming handles 100 letters
  in a fraction of a millisecond.
- **BFS vs DFS:** in 1000 random mazes DFS never found the shortest path, and its paths were about 2.7x longer.
- **Fractional knapsack:** sorting by value per kg was optimal in 100% of cases, "most valuable first" in about 26%.
- **Binary vs linear search:** at most 10 guesses for 1000 numbers instead of up to 1000, and thousands of
  times faster on a sorted list of a million numbers.
- **Topological sort:** only 40 of the 5040 possible orders of the launch checklist are valid. Kahn's algorithm
  and DFS both order 1000 tasks with 10,000 rules in under a millisecond and both detect impossible (looping) plans.
- **Sorting the Hall of Fame:** quick sort broke the tie rule 4420 times with 10,000 players and slowed down
  badly on already sorted lists; merge sort is stable and always O(n log n).

## What's new in this version

This is an updated and extended version of *Astro's Space Rescue*, the original 7-level Algorithms Lab project:

- every level is now played by you, then graded against the algorithm's optimal answer
- two new levels: **Firewall Hack** (binary search) and **Launch Sequence** (topological sort)
- fixed: pilot names with spaces, a Hall of Fame that was never loaded back, and a rank that was always about #5-6
- new hacker-style interface, badges, titles, mission report, practice mode, settings and credits
- the whole game in one `main.cpp` with clearly marked parts, and a built-in main world

Details: [CHANGELOG.md](CHANGELOG.md)

## Credits

Made by **Nafees Munsarim**, an updated version of Algorithms Lab Project.
Based on *Astro's Space Rescue*, the original 7-level team project for the Algorithms Lab course.
