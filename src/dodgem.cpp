#include "dodgem.hpp"

#include <algorithm>
#include <limits>

namespace dodgem {

namespace {
constexpr int WIN = 100000;

// Direction of travel for each side.
constexpr int dRow(Player p) { return p == Player::A ? 1 : 0; }
constexpr int dCol(Player p) { return p == Player::A ? 0 : 1; }
constexpr Cell own(Player p) { return p == Player::A ? Cell::A : Cell::B; }
constexpr Cell rival(Player p) { return p == Player::A ? Cell::B : Cell::A; }
constexpr Player other(Player p) { return p == Player::A ? Player::B : Player::A; }
bool inside(int r, int c) { return r >= 0 && r < N && c >= 0 && c < N; }
}  // namespace

Board::Board() {
    for (auto& row : cells_) row.fill(Cell::Empty);
    for (int j = 1; j < N - 1; ++j) cells_[0][j] = Cell::A;
    for (int i = 1; i < N - 1; ++i) cells_[i][0] = Cell::B;
}

Board Board::fromRows(const std::array<const char*, N>& rows) {
    Board b;
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) b.cells_[i][j] = static_cast<Cell>(rows[i][j]);
    return b;
}

std::vector<Move> Board::legalMoves(Player p) const {
    std::vector<Move> moves;
    const int dr = dRow(p), dc = dCol(p);
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            if (cells_[i][j] != own(p)) continue;
            const int r1 = i + dr, c1 = j + dc, r2 = i + 2 * dr, c2 = j + 2 * dc;
            if (!inside(r1, c1)) continue;
            if (cells_[r1][c1] == Cell::Empty)
                moves.push_back({i, j, r1, c1});
            else if (cells_[r1][c1] == rival(p) && inside(r2, c2) && cells_[r2][c2] == Cell::Empty)
                moves.push_back({i, j, r2, c2});
        }
    }
    return moves;
}

void Board::apply(const Move& m) {
    cells_[m.toRow][m.toCol] = cells_[m.fromRow][m.fromCol];
    cells_[m.fromRow][m.fromCol] = Cell::Empty;
}

void Board::undo(const Move& m) {
    cells_[m.fromRow][m.fromCol] = cells_[m.toRow][m.toCol];
    cells_[m.toRow][m.toCol] = Cell::Empty;
}

bool Board::aHome() const {
    for (int j = 1; j < N - 1; ++j)
        if (cells_[N - 1][j] != Cell::A) return false;
    return true;
}

bool Board::bHome() const {
    for (int i = 1; i < N - 1; ++i)
        if (cells_[i][N - 1] != Cell::B) return false;
    return true;
}

Outcome Board::outcome(Player toMove) const {
    if (aHome()) return Outcome::AWins;
    if (bHome()) return Outcome::BWins;
    if (legalMoves(toMove).empty() && legalMoves(other(toMove)).empty()) return Outcome::Draw;
    return Outcome::Ongoing;
}

int evaluate(const Board& b) {
    // Race progress (each side needs 3 pieces x 4 steps) plus a small
    // mobility term: restricting the opponent's options matters in a race.
    int aProgress = 0, bProgress = 0;
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            if (b.at(i, j) == Cell::A) aProgress += i;
            if (b.at(i, j) == Cell::B) bProgress += j;
        }
    const int mobility = static_cast<int>(b.legalMoves(Player::A).size()) -
                         static_cast<int>(b.legalMoves(Player::B).size());
    return 10 * (aProgress - bProgress) + mobility;
}

namespace {
int search(Board& b, Player toMove, int depth, int ply, int alpha, int beta, long long& nodes) {
    ++nodes;
    switch (b.outcome(toMove)) {
        case Outcome::AWins: return WIN - ply;   // prefer faster wins...
        case Outcome::BWins: return -WIN + ply;  // ...and slower losses
        case Outcome::Draw: return 0;
        case Outcome::Ongoing: break;
    }
    if (depth == 0) return evaluate(b);

    const auto moves = b.legalMoves(toMove);
    if (moves.empty())  // forced pass
        return search(b, other(toMove), depth - 1, ply + 1, alpha, beta, nodes);

    const bool maximising = toMove == Player::A;
    int best = maximising ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (const Move& m : moves) {
        b.apply(m);
        const int score = search(b, other(toMove), depth - 1, ply + 1, alpha, beta, nodes);
        b.undo(m);  // backtrack
        if (maximising) {
            best = std::max(best, score);
            alpha = std::max(alpha, best);
        } else {
            best = std::min(best, score);
            beta = std::min(beta, best);
        }
        if (alpha >= beta) break;  // prune: the opponent will avoid this line
    }
    return best;
}
}  // namespace

SearchResult bestMove(Board& b, Player toMove, int depth) {
    SearchResult result;
    const auto moves = b.legalMoves(toMove);
    if (moves.empty() || depth < 1) return result;

    const bool maximising = toMove == Player::A;
    int alpha = std::numeric_limits<int>::min(), beta = std::numeric_limits<int>::max();
    result.score = maximising ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (const Move& m : moves) {
        b.apply(m);
        const int score = search(b, other(toMove), depth - 1, 1, alpha, beta, result.nodes);
        b.undo(m);
        if (!result.hasMove || (maximising ? score > result.score : score < result.score)) {
            result = {true, m, score, result.nodes};
        }
        if (maximising) alpha = std::max(alpha, result.score);
        else beta = std::min(beta, result.score);
    }
    return result;
}

}  // namespace dodgem
