#include "Game7_4x4.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <utility>

FourByFourBoard::FourByFourBoard() : bgf::Board<char>(4, 4, BLANK) {
    // Starting arrangement shown in the assignment: O X O X / empty rows / X O X O.
    board[0] = {'O', 'X', 'O', 'X'};
    board[3] = {'X', 'O', 'X', 'O'};
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;
    const auto from = move.get_origin();
    if (!from) return false;

    const int to_x = move.get_x();
    const int to_y = move.get_y();
    const int from_x = from->first;
    const int from_y = from->second;
    const char symbol = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) return false;
    if (board[from_x][from_y] != symbol || board[to_x][to_y] != BLANK) return false;
    if (std::abs(from_x - to_x) + std::abs(from_y - to_y) != 1) return false;

    board[from_x][from_y] = BLANK;
    board[to_x][to_y] = symbol;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;
    const auto from = move.get_origin();
    if (!from) return false;

    const int to_x = move.get_x();
    const int to_y = move.get_y();
    const int from_x = from->first;
    const int from_y = from->second;
    const char symbol = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) return false;
    if (board[to_x][to_y] != symbol || board[from_x][from_y] != BLANK) return false;

    board[to_x][to_y] = BLANK;
    board[from_x][from_y] = symbol;
    --n_moves;
    return true;
}

bool FourByFourBoard::has_three(char symbol) const {
    const int directions[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] != symbol) continue;
            for (const auto& d : directions) {
                const int r2 = r + 2 * d[0];
                const int c2 = c + 2 * d[1];
                if (in_bounds(r2, c2) && board[r + d[0]][c + d[1]] == symbol && board[r2][c2] == symbol)
                    return true;
            }
        }
    }
    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>&) const {
    return get_valid_moves('X').empty() || get_valid_moves('O').empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const int directions[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (board[r][c] != symbol) continue;
            for (const auto& d : directions) {
                const int nr = r + d[0];
                const int nc = c + d[1];
                if (in_bounds(nr, nc) && board[nr][nc] == BLANK)
                    moves.emplace_back(nr, nc, symbol, r, c);
            }
        }
    }
    return moves;
}

FourByFourAI::FourByFourAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char FourByFourAI::opponent_symbol() const { return symbol == 'X' ? 'O' : 'X'; }

int FourByFourAI::evaluate(const FourByFourBoard& b) const {
    if (b.is_win(*this)) return 10000;
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);
    if (b.is_win(opponent)) return -10000;

    int score = 0;
    const int directions[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    const auto& cells = b.get_board_matrix();
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            for (const auto& d : directions) {
                int er = r + 2 * d[0], ec = c + 2 * d[1];
                if (er < 0 || er >= 4 || ec < 0 || ec >= 4) continue;
                int mine = 0, theirs = 0;
                for (int k = 0; k < 3; ++k) {
                    char v = cells[r + k * d[0]][c + k * d[1]];
                    mine += (v == symbol);
                    theirs += (v == opponent_symbol());
                }
                if (theirs == 0) score += (mine == 1 ? 2 : mine == 2 ? 18 : mine == 3 ? 10000 : 0);
                if (mine == 0) score -= (theirs == 1 ? 2 : theirs == 2 ? 20 : theirs == 3 ? 10000 : 0);
            }
        }
    }
    return score;
}

int FourByFourAI::minimax(FourByFourBoard& b, int depth, int alpha, int beta, bool maximizing) const {
    bgf::Player<char> self("AI", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);
    if (b.is_win(self)) return 10000 - depth;
    if (b.is_win(opponent)) return depth - 10000;
    if (depth == 4 || b.is_draw(self)) return evaluate(b);

    const char moving_symbol = maximizing ? symbol : opponent_symbol();
    auto moves = b.get_valid_moves(moving_symbol);
    if (moves.empty()) return evaluate(b);

    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            b.update_board(move);
            best = std::max(best, minimax(b, depth + 1, alpha, beta, false));
            b.undo_move(move);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }

    int best = std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        b.update_board(move);
        best = std::min(best, minimax(b, depth + 1, alpha, beta, true));
        b.undo_move(move);
        beta = std::min(beta, best);
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<bgf::Move<char>> FourByFourAI::choose_move() {
    const auto* original = get_board_ptr();
    if (!original) return std::nullopt;
    auto copy_base = original->clone();
    auto* copy = dynamic_cast<FourByFourBoard*>(copy_base.get());
    if (!copy) return std::nullopt;

    auto moves = copy->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;
    for (const auto& move : moves) {
        copy->update_board(move);
        int score = minimax(*copy, 0, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        copy->undo_move(move);
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

FourByFourConsoleUI::FourByFourConsoleUI() : bgf::ConsoleUI<char>(2) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create = [this](const std::string& label, char mark) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        auto type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, mark);
        if (type == bgf::PlayerType::AI) return std::make_shared<FourByFourAI>(name, mark);
        return std::make_shared<bgf::Player<char>>(name, mark, bgf::PlayerType::HUMAN);
    };
    return {create("Player X", 'X'), create("Player O", 'O')};
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int from_r, from_c, to_r, to_c;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << ") - enter FROM row col then TO row col (0..3): ";
    while (!(std::cin >> from_r >> from_c >> to_r >> to_c) ||
           from_r < 0 || from_r > 3 || from_c < 0 || from_c > 3 ||
           to_r < 0 || to_r > 3 || to_c < 0 || to_c > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter four coordinates from 0 to 3: ";
    }
    return bgf::Move<char>(to_r, to_c, player.get_symbol(), from_r, from_c);
}
