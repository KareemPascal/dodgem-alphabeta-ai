# Dodgem: C++ race game with a backtracking (minimax + alpha-beta) AI

A two-player race on a 5×5 board, playable against the computer in an SFML
window. You move the **B** pieces right; the AI moves the **A** pieces down.

```
start            A wins when        B wins when
. A A A .        . . . . .          . . . . .
B . . . .        . . . . .          . . . . B
B . . . .        . . . . .          . . . . B
B . . . .        . . . . .          . . . . B
. . . . .        . A A A .          . . . . .
```

A piece steps one cell forward into an empty cell, or jumps a single opposing
piece directly ahead. A player with no legal move passes. If neither side can
move, the game is a draw.

## The AI

`bestMove()` in [`src/dodgem.cpp`](src/dodgem.cpp) is a depth-limited
**minimax search with alpha-beta pruning**, implemented as backtracking: each
candidate move is applied to the board, searched recursively, then undone.
The board is never copied.

- Terminal scores prefer faster wins and slower losses (`WIN − ply`).
- The leaf evaluation is race progress (rows advanced by A minus columns
  advanced by B) plus a small mobility term, since boxing the opponent in
  matters.
- Forced passes and mutual blockade (draw) are handled inside the search.
- Depth 6 by default, adjustable in-game with keys 1–9. Pruning keeps depth 8
  under two million nodes (checked by a test).

The first version picked the move that left the opponent the fewest replies,
a one-move greedy heuristic. It also called the AI's move function inside its
"can A move?" check, which silently made an extra move. The rewrite separates
rule checks from moves and searches several moves ahead.

## Build & play

Requires CMake ≥ 3.20 and a C++20 compiler. SFML 2.6 is used if installed,
otherwise CMake fetches it.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release     # rule + search tests (no SFML needed)
./build/dodgem                        # click a highlighted blue piece to move it
```

Controls: **click** to move, **U** to undo, **R** to restart, **1–9** to set AI depth.
`-DDODGEM_BUILD_GUI=OFF` builds only the logic library and tests.

## Layout

```
src/dodgem.hpp|cpp   rules, move generation, make/unmake, minimax + alpha-beta
src/main.cpp         SFML front-end (shapes only, no font files)
tests/               dependency-free tests: rules, jumps, undo, wins, forced win, pruning
```

## Licence

© Kareem Zakaria, All Rights Reserved (see [LICENSE](LICENSE)).
