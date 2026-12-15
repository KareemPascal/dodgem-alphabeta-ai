// Dependency-free tests for the game rules and the search.
#include <cstdlib>
#include <iostream>

#include "../src/dodgem.hpp"

using namespace dodgem;

static int failures = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << __FILE__ << ":" << __LINE__ << "  FAILED: " #cond "\n"; \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

static void startPosition() {
    Board b;
    CHECK(b.legalMoves(Player::A).size() == 3);
    CHECK(b.legalMoves(Player::B).size() == 3);
    CHECK(b.outcome(Player::B) == Outcome::Ongoing);
}

static void jumpsOverOpponent() {
    // A at (1,2) with B directly below at (2,2): A may jump to (3,2).
    Board b = Board::fromRows({".....", "..A..", "..B..", ".....", "....."});
    const auto moves = b.legalMoves(Player::A);
    CHECK(moves.size() == 1);
    CHECK((moves[0] == Move{1, 2, 3, 2}));
}

static void blockedPieceCannotMove() {
    // A at (1,2), B at (2,2) and another piece at (3,2): no step, no jump.
    Board b = Board::fromRows({".....", "..A..", "..B..", "..A..", "....."});
    for (const Move& m : b.legalMoves(Player::A)) CHECK(!(m.fromRow == 1 && m.fromCol == 2));
}

static void applyUndoRestoresBoard() {
    Board b;
    const Board before = b;
    for (const Move& m : b.legalMoves(Player::A)) {
        b.apply(m);
        b.undo(m);
    }
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) CHECK(b.at(i, j) == before.at(i, j));
}

static void detectsWinsAndDraw() {
    CHECK(Board::fromRows({".....", "B....", "B....", "B....", ".AAA."}).outcome(Player::B) == Outcome::AWins);
    CHECK(Board::fromRows({".AAA.", "....B", "....B", "....B", "....."}).outcome(Player::A) == Outcome::BWins);
}

static void takesImmediateWin() {
    // Two A pieces already home; the third is one step away.
    Board b = Board::fromRows({".....", "B....", "B..A.", "B....", ".AA.."});
    // (2,3) -> (3,3) is not yet home; the winning line needs two A moves,
    // and B cannot interfere in time, so search must find a forced win.
    const SearchResult r = bestMove(b, Player::A, 4);
    CHECK(r.hasMove);
    CHECK((r.move == Move{2, 3, 3, 3}));
    CHECK(r.score > 50000);
}

static void searchLeavesBoardUntouched() {
    Board b;
    const Board before = b;
    bestMove(b, Player::A, 6);
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) CHECK(b.at(i, j) == before.at(i, j));
}

static void alphaBetaPrunes() {
    Board b1, b2;
    const long long shallow = bestMove(b1, Player::A, 4).nodes;
    const long long deep = bestMove(b2, Player::A, 8).nodes;
    CHECK(deep > shallow);
    CHECK(deep < 2'000'000);  // pruning keeps depth 8 interactive
}

int main() {
    startPosition();
    jumpsOverOpponent();
    blockedPieceCannotMove();
    applyUndoRestoresBoard();
    detectsWinsAndDraw();
    takesImmediateWin();
    searchLeavesBoardUntouched();
    alphaBetaPrunes();
    if (failures) {
        std::cerr << failures << " check(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All tests passed\n";
    return EXIT_SUCCESS;
}
