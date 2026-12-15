#include "ObstaclesGame.h"

#include <algorithm>
#include <random>

namespace {
    std::mt19937& game_rng() {
        static std::mt19937 rng(std::random_device{}());
        return rng;
    }
}

ObstaclesBoard::ObstaclesBoard()
    : bgf::Board<char>(6, 6, ' '), moves_in_round(0) {
}

bool ObstaclesBoard::update_board(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int col = move.get_y();
    const char symbol = move.get_symbol();

    // Only X or O can be placed in an empty cell inside the board.
    if (!in_bounds(row, col) || (symbol != 'X' && symbol != 'O'))
        return false;

    if (board[row][col] != ' ')
        return false;

    board[row][col] = symbol;
    ++n_moves;
    ++moves_in_round;

    // A round is complete after both players have made one move.
    // Do not add obstacles after a winning move.
    if (moves_in_round == 2) {
        moves_in_round = 0;
        if (!has_four(symbol))
            add_random_obstacles();
    }

    return true;
}

void ObstaclesBoard::add_random_obstacles() {
    std::vector<std::pair<int, int>> empty_cells;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == ' ')
                empty_cells.push_back({r, c});
        }
    }

    // Randomly block up to two currently empty cells.
    std::shuffle(empty_cells.begin(), empty_cells.end(), game_rng());
    const int count = std::min(2, static_cast<int>(empty_cells.size()));

    for (int i = 0; i < count; ++i) {
        const auto [r, c] = empty_cells[i];
        board[r][c] = '#';
    }
}

bool ObstaclesBoard::has_four(char symbol) const {
    const int directions[4][2] = {
        {0, 1},   // horizontal
        {1, 0},   // vertical
        {1, 1},   // diagonal down-right
        {1, -1}   // diagonal down-left
    };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol)
                continue;

            for (const auto& direction : directions) {
                const int dr = direction[0];
                const int dc = direction[1];
                bool four_found = true;

                for (int step = 1; step < 4; ++step) {
                    const int nr = r + dr * step;
                    const int nc = c + dc * step;

                    if (!in_bounds(nr, nc) || board[nr][nc] != symbol) {
                        four_found = false;
                        break;
                    }
                }

                if (four_found)
                    return true;
            }
        }
    }

    return false;
}

bool ObstaclesBoard::is_win(const bgf::Player<char>& player) const {
    return has_four(player.get_symbol());
}

bool ObstaclesBoard::is_draw(const bgf::Player<char>&) const {
    // The game is a draw when there are no empty cells and no player has won.
    for (const auto& row : board) {
        for (char cell : row) {
            if (cell == ' ')
                return false;
        }
    }
    return true;
}

std::vector<bgf::Move<char>> ObstaclesBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    if (symbol != 'X' && symbol != 'O')
        return moves;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == ' ')
                moves.emplace_back(r, c, symbol);
        }
    }

    return moves;
}
