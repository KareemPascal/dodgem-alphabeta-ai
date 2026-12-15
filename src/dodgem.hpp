// Dodgem-style race game on a 5x5 board, with a backtracking (minimax +
// alpha-beta) AI. Pure logic: no graphics dependency, so it is unit-testable.
//
// Rules
//   A (AI) starts on the top row (columns 1..3) and moves DOWN.
//   B (human) starts on the left column (rows 1..3) and moves RIGHT.
//   A piece steps one cell forward into an empty cell, or jumps over a single
//   opposing piece directly ahead into the empty cell behind it.
//   A wins when all its pieces fill the bottom row; B wins when all its pieces
//   fill the right column. A player with no legal move passes; if neither can
//   move, the game is a draw.
#pragma once
#include <array>
#include <vector>

namespace dodgem {

constexpr int N = 5;
enum class Cell : char { Empty = '.', A = 'A', B = 'B' };
enum class Player { A, B };
enum class Outcome { Ongoing, AWins, BWins, Draw };

struct Move {
    int fromRow, fromCol, toRow, toCol;
    bool operator==(const Move&) const = default;
};

class Board {
public:
    Board();                                     // standard start position
    static Board fromRows(const std::array<const char*, N>& rows); // for tests

    Cell at(int r, int c) const { return cells_[r][c]; }
    std::vector<Move> legalMoves(Player p) const;
    void apply(const Move& m);                   // make
    void undo(const Move& m);                    // unmake (backtracking step)
    Outcome outcome(Player toMove) const;

private:
    std::array<std::array<Cell, N>, N> cells_{};
    bool aHome() const;
    bool bHome() const;
};

struct SearchResult {
    bool hasMove = false;
    Move move{};
    int score = 0;
    long long nodes = 0;
};

// Minimax with alpha-beta pruning, searching `depth` plies (A maximises).
// Moves are made and unmade on the board in place: classic backtracking.
SearchResult bestMove(Board& board, Player toMove, int depth);

int evaluate(const Board& board);                // static heuristic, A's view

}  // namespace dodgem
