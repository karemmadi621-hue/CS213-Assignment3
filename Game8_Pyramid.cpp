#include "Game8_Pyramid.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

namespace {
const std::vector<std::vector<std::pair<int, int>>>& winning_lines() {
    static const std::vector<std::vector<std::pair<int, int>>> lines = {
        {{1, 0}, {1, 1}, {1, 2}},
        {{2, 0}, {2, 1}, {2, 2}},
        {{2, 1}, {2, 2}, {2, 3}},
        {{2, 2}, {2, 3}, {2, 4}},
        {{0, 2}, {1, 2}, {2, 2}},
        {{0, 2}, {1, 1}, {2, 0}},
        {{0, 2}, {1, 3}, {2, 4}}
    };
    return lines;
}
}

PyramidBoard::PyramidBoard() : bgf::Board<char>(3, 5, BLANK) {
    // The pyramid has 1 cell on top, 3 in the middle and 5 at the base.
    for (int c = 0; c < 5; ++c) board[0][c] = '#';
    board[0][2] = BLANK;
    board[1][0] = '#';
    board[1][4] = '#';
}

bool PyramidBoard::valid_cell(int row, int col) const {
    if (!in_bounds(row, col)) return false;
    return board[row][col] != '#';
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int r = move.get_x(), c = move.get_y();
    if (!valid_cell(r, c) || board[r][c] != BLANK) return false;
    if (move.has_origin()) return false;
    board[r][c] = move.get_symbol();
    ++n_moves;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int r = move.get_x(), c = move.get_y();
    if (!valid_cell(r, c) || board[r][c] != move.get_symbol()) return false;
    board[r][c] = BLANK;
    --n_moves;
    return true;
}

bool PyramidBoard::has_three(char symbol) const {
    for (const auto& line : winning_lines()) {
        bool complete = true;
        for (const auto& cell : line)
            if (board[cell.first][cell.second] != symbol) complete = false;
        if (complete) return true;
    }
    return false;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}

bool PyramidBoard::is_draw(const bgf::Player<char>&) const { return n_moves >= 9; }

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            if (valid_cell(r, c) && board[r][c] == BLANK)
                moves.emplace_back(r, c, symbol);
    return moves;
}

std::vector<std::vector<char>> PyramidBoard::get_display_matrix() const {
    auto display = board;
    for (auto& row : display)
        for (char& cell : row)
            if (cell == '#') cell = ' ';
    return display;
}

PyramidAI::PyramidAI(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char PyramidAI::opponent_symbol() const { return symbol == 'X' ? 'O' : 'X'; }

int PyramidAI::minimax(PyramidBoard& board, int depth, int alpha, int beta, bool maximizing) const {
    bgf::Player<char> self("AI", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);
    if (board.is_win(self)) return 10 - depth;
    if (board.is_win(opponent)) return depth - 10;
    if (board.is_draw(self)) return 0;

    char moving = maximizing ? symbol : opponent_symbol();
    auto moves = board.get_valid_moves(moving);
    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            board.update_board(move);
            best = std::max(best, minimax(board, depth + 1, alpha, beta, false));
            board.undo_move(move);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }

    int best = std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        board.update_board(move);
        best = std::min(best, minimax(board, depth + 1, alpha, beta, true));
        board.undo_move(move);
        beta = std::min(beta, best);
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<bgf::Move<char>> PyramidAI::choose_move() {
    const auto* original = get_board_ptr();
    if (!original) return std::nullopt;
    auto copy_base = original->clone();
    auto* copy = dynamic_cast<PyramidBoard*>(copy_base.get());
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

PyramidConsoleUI::PyramidConsoleUI() : bgf::ConsoleUI<char>(2) {}

void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() != 3 || matrix[0].size() != 5) return;
    std::cout << "\n          " << matrix[0][2] << "\n";
    std::cout << "       " << matrix[1][1] << " | " << matrix[1][2] << " | " << matrix[1][3] << "\n";
    std::cout << "    " << matrix[2][0] << " | " << matrix[2][1] << " | " << matrix[2][2]
              << " | " << matrix[2][3] << " | " << matrix[2][4] << "\n\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    auto create = [this](const std::string& label, char mark) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        auto type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, mark);
        if (type == bgf::PlayerType::AI) return std::make_shared<PyramidAI>(name, mark);
        return std::make_shared<bgf::Player<char>>(name, mark, bgf::PlayerType::HUMAN);
    };
    return {create("Player X", 'X'), create("Player O", 'O')};
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << ") - enter row and column (0..2, 0..4): ";
    while (!(std::cin >> r >> c) || r < 0 || r > 2 || c < 0 || c > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row 0..2 and column 0..4: ";
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}
