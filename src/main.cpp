// SFML front-end. You play B (blue, moving right); the AI plays A (red,
// moving down). Click one of your pieces to move it.
//   U: undo your last move    R: restart    1-9: AI search depth (default 6)
#include <SFML/Graphics.hpp>

#include <iostream>
#include <string>
#include <vector>

#include "dodgem.hpp"

using namespace dodgem;

namespace {
constexpr int CELL = 110;

struct Snapshot {
    Board board;
    Player toMove;
};

std::string status(Outcome o, Player toMove) {
    switch (o) {
        case Outcome::AWins: return "AI (A) wins - press R to restart";
        case Outcome::BWins: return "You (B) win! - press R to restart";
        case Outcome::Draw: return "Draw: nobody can move - press R";
        default: return toMove == Player::B ? "Your move" : "AI thinking...";
    }
}
}  // namespace

int main() {
    sf::RenderWindow window(sf::VideoMode(N * CELL, N * CELL), "Dodgem - you are B (blue)");
    window.setFramerateLimit(60);

    Board board;
    Player toMove = Player::B;  // human starts
    int depth = 6;
    std::vector<Snapshot> history;
    std::string lastStatus;

    while (window.isOpen()) {
        Outcome outcome = board.outcome(toMove);

        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::R) {
                    board = Board();
                    toMove = Player::B;
                    history.clear();
                } else if (event.key.code == sf::Keyboard::U && !history.empty()) {
                    board = history.back().board;  // back to before the human's move
                    toMove = history.back().toMove;
                    history.pop_back();
                } else if (event.key.code >= sf::Keyboard::Num1 && event.key.code <= sf::Keyboard::Num9) {
                    depth = 1 + (event.key.code - sf::Keyboard::Num1);
                    std::cout << "AI depth set to " << depth << "\n";
                }
            }
            if (outcome == Outcome::Ongoing && toMove == Player::B &&
                event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                const int row = event.mouseButton.y / CELL, col = event.mouseButton.x / CELL;
                for (const Move& m : board.legalMoves(Player::B)) {
                    if (m.fromRow == row && m.fromCol == col) {
                        history.push_back({board, toMove});
                        board.apply(m);
                        toMove = Player::A;
                        break;
                    }
                }
            }
        }

        outcome = board.outcome(toMove);
        if (outcome == Outcome::Ongoing) {
            if (board.legalMoves(toMove).empty()) {
                std::cout << (toMove == Player::A ? "AI" : "You") << " cannot move: turn passes.\n";
                toMove = toMove == Player::A ? Player::B : Player::A;
            } else if (toMove == Player::A) {
                const SearchResult r = bestMove(board, Player::A, depth);
                board.apply(r.move);
                std::cout << "AI moved (" << r.move.fromRow << "," << r.move.fromCol << ") -> ("
                          << r.move.toRow << "," << r.move.toCol << "), eval " << r.score << ", "
                          << r.nodes << " nodes\n";
                toMove = Player::B;
            }
        }

        const std::string s = status(board.outcome(toMove), toMove);
        if (s != lastStatus) {
            window.setTitle("Dodgem - " + s);
            lastStatus = s;
        }

        // Draw: board, goal lines, pieces (shapes only, so no font is needed).
        window.clear(sf::Color(245, 245, 245));
        const auto movable = toMove == Player::B ? board.legalMoves(Player::B) : std::vector<Move>{};
        for (int i = 0; i < N; ++i) {
            for (int j = 0; j < N; ++j) {
                sf::RectangleShape cell({CELL - 4.f, CELL - 4.f});
                cell.setPosition(j * CELL + 2.f, i * CELL + 2.f);
                const bool goalA = i == N - 1 && j > 0 && j < N - 1;
                const bool goalB = j == N - 1 && i > 0 && i < N - 1;
                cell.setFillColor(goalA ? sf::Color(250, 225, 225)
                                  : goalB ? sf::Color(220, 232, 252) : sf::Color(228, 228, 228));
                window.draw(cell);

                const Cell c = board.at(i, j);
                if (c == Cell::Empty) continue;
                sf::CircleShape piece(CELL * 0.32f);
                piece.setOrigin(piece.getRadius(), piece.getRadius());
                piece.setPosition(j * CELL + CELL / 2.f, i * CELL + CELL / 2.f);
                piece.setFillColor(c == Cell::A ? sf::Color(210, 60, 60) : sf::Color(40, 110, 220));
                for (const Move& m : movable)
                    if (m.fromRow == i && m.fromCol == j) {
                        piece.setOutlineThickness(4.f);
                        piece.setOutlineColor(sf::Color(30, 30, 30));
                    }
                window.draw(piece);
            }
        }
        window.display();
    }
    return 0;
}
