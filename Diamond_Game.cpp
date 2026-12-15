#include "Diamond_Game.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>

namespace {
    struct DiamondLine {
        int r0;
        int c0;
        int dr;
        int dc;
        int len;
    };

    char upper_symbol(char symbol) {
        return static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
    }

    const std::vector<DiamondLine>& get_diamond_lines() {
        static const std::vector<DiamondLine> lines = []() {
            std::vector<DiamondLine> result;
            const int directions[4][2] = {
                {0, 1}, {1, 0}, {1, 1}, {1, -1}
            };

            for (int row = 0; row < 5; ++row) {
                for (int col = 0; col < 5; ++col) {
                    for (const auto& direction : directions) {
                        for (int length : {3, 4}) {
                            bool valid = true;
                            for (int k = 0; k < length; ++k) {
                                int r = row + k * direction[0];
                                int c = col + k * direction[1];
                                if (!DiamondBoard::is_in_diamond(r, c)) {
                                    valid = false;
                                    break;
                                }
                            }
                            if (valid) {
                                result.push_back({row, col, direction[0], direction[1], length});
                            }
                        }
                    }
                }
            }
            return result;
        }();
        return lines;
    }

    int score_lines_for_symbol(const DiamondBoard& board_state, char symbol) {
        int score = 0;
        const auto& matrix = board_state.get_board_matrix();

        for (const auto& line : get_diamond_lines()) {
            int own = 0;
            int blocked_by_opponent = 0;

            for (int k = 0; k < line.len; ++k) {
                char cell = matrix[line.r0 + k * line.dr][line.c0 + k * line.dc];
                if (cell == symbol) {
                    ++own;
                } else if (cell != DiamondBoard::EMPTY_CELL) {
                    ++blocked_by_opponent;
                }
            }

            if (blocked_by_opponent > 0) {
                continue;
            }

            if (line.len == 3) {
                if (own == 3) score += 120;
                else if (own == 2) score += 25;
                else if (own == 1) score += 4;
            } else { // A line of four
                if (own == 4) score += 220;
                else if (own == 3) score += 55;
                else if (own == 2) score += 12;
                else if (own == 1) score += 3;
            }
        }
        return score;
    }
}

DiamondBoard::DiamondBoard() : bgf::Board<char>(5, 5, BLOCKED_CELL) {
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            if (is_in_diamond(row, col)) {
                board[row][col] = EMPTY_CELL;
            }
        }
    }
    build_lines();
}

bool DiamondBoard::is_in_diamond(int x, int y) {
    return x >= 0 && x < 5 && y >= 0 && y < 5 &&
           (std::abs(x - 2) + std::abs(y - 2) <= 2);
}

void DiamondBoard::build_lines() {
    lines_of_three.clear();
    lines_of_four.clear();

    const int directions[4][2] = {
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    };

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            for (const auto& direction : directions) {
                const int dr = direction[0];
                const int dc = direction[1];

                Line line3;
                bool valid3 = true;
                for (int k = 0; k < 3; ++k) {
                    int r = row + k * dr;
                    int c = col + k * dc;
                    if (!is_in_diamond(r, c)) {
                        valid3 = false;
                        break;
                    }
                    line3.emplace_back(r, c);
                }
                if (valid3) {
                    lines_of_three.push_back(std::move(line3));
                }

                Line line4;
                bool valid4 = true;
                for (int k = 0; k < 4; ++k) {
                    int r = row + k * dr;
                    int c = col + k * dc;
                    if (!is_in_diamond(r, c)) {
                        valid4 = false;
                        break;
                    }
                    line4.emplace_back(r, c);
                }
                if (valid4) {
                    lines_of_four.push_back(std::move(line4));
                }
            }
        }
    }
}

bool DiamondBoard::line_matches_symbol(const Line& line, char symbol) const {
    if (line.empty()) {
        return false;
    }

    for (const auto& cell : line) {
        if (board[cell.first][cell.second] != symbol) {
            return false;
        }
    }
    return true;
}

bool DiamondBoard::are_different_directions(const Line& a, const Line& b) const {
    if (a.size() < 2 || b.size() < 2) {
        return false;
    }

    auto direction_of = [](const Line& line) {
        int dr = line[1].first - line[0].first;
        int dc = line[1].second - line[0].second;
        if (dr < 0 || (dr == 0 && dc < 0)) {
            dr = -dr;
            dc = -dc;
        }
        return std::make_pair(dr, dc);
    };

    return direction_of(a) != direction_of(b);
}

int DiamondBoard::shared_cell_count(const Line& a, const Line& b) const {
    int shared = 0;
    for (const auto& cell_a : a) {
        for (const auto& cell_b : b) {
            if (cell_a == cell_b) {
                ++shared;
            }
        }
    }
    return shared;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    const int x = move.get_x();
    const int y = move.get_y();
    const char symbol = upper_symbol(move.get_symbol());

    if (!is_in_diamond(x, y)) return false;
    if (board[x][y] != EMPTY_CELL) return false;
    if (symbol != 'X' && symbol != 'O') return false;

    board[x][y] = symbol;
    ++n_moves;
    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    const char symbol = upper_symbol(player.get_symbol());
    if (symbol != 'X' && symbol != 'O') {
        return false;
    }

    for (const auto& line3 : lines_of_three) {
        if (!line_matches_symbol(line3, symbol)) continue;

        for (const auto& line4 : lines_of_four) {
            if (!line_matches_symbol(line4, symbol)) continue;

            // The two completed lines must have different directions.
            // They may be separate or share exactly one cell.
            if (are_different_directions(line3, line4) &&
                shared_cell_count(line3, line4) <= 1) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < MAX_DIAMOND_MOVES || is_win(player)) {
        return false;
    }

    const char player_symbol = upper_symbol(player.get_symbol());
    const char opponent_symbol = (player_symbol == 'X') ? 'O' : 'X';
    bgf::Player<char> opponent_probe("Opponent", opponent_symbol, bgf::PlayerType::HUMAN);

    // A full board is a draw only if neither player has completed the winning pattern.
    return !is_win(opponent_probe);
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    const int x = move.get_x();
    const int y = move.get_y();
    const char symbol = upper_symbol(move.get_symbol());

    if (!is_in_diamond(x, y)) return false;
    // Do not erase a cell unless it contains the symbol from this exact move.
    if (board[x][y] != symbol) return false;

    board[x][y] = EMPTY_CELL;
    if (n_moves > 0) {
        --n_moves;
    }
    return true;
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const char normalized_symbol = upper_symbol(symbol);
    if (normalized_symbol != 'X' && normalized_symbol != 'O') {
        return moves;
    }

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            if (is_in_diamond(row, col) && board[row][col] == EMPTY_CELL) {
                moves.emplace_back(row, col, normalized_symbol);
            }
        }
    }
    return moves;
}

DiamondSmartAIPlayer::DiamondSmartAIPlayer(std::string name,
                                           char symbol,
                                           int search_depth)
    : bgf::Player<char>(std::move(name), upper_symbol(symbol), bgf::PlayerType::AI),
      max_depth(std::max(1, search_depth)) {}

int DiamondSmartAIPlayer::evaluate_board(const DiamondBoard& board_state,
                                         char ai_symbol,
                                         char opponent_symbol) const {
    bgf::Player<char> ai_probe("AI", ai_symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe("Opponent", opponent_symbol, bgf::PlayerType::HUMAN);

    if (board_state.is_win(ai_probe)) return 100000;
    if (board_state.is_win(opponent_probe)) return -100000;
    if (board_state.is_draw(ai_probe)) return 0;

    return score_lines_for_symbol(board_state, ai_symbol) -
           score_lines_for_symbol(board_state, opponent_symbol);
}

int DiamondSmartAIPlayer::minimax(DiamondBoard& board_state,
                                  int depth,
                                  bool is_maximizing,
                                  char ai_symbol,
                                  char opponent_symbol,
                                  int alpha,
                                  int beta) const {
    bgf::Player<char> ai_probe("AI", ai_symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe("Opponent", opponent_symbol, bgf::PlayerType::HUMAN);

    if (board_state.is_win(ai_probe)) return 100000 + depth;
    if (board_state.is_win(opponent_probe)) return -100000 - depth;
    if (board_state.is_draw(ai_probe)) return 0;
    if (depth <= 0) return evaluate_board(board_state, ai_symbol, opponent_symbol);

    const char turn_symbol = is_maximizing ? ai_symbol : opponent_symbol;
    const auto moves = board_state.get_valid_moves(turn_symbol);
    if (moves.empty()) {
        return evaluate_board(board_state, ai_symbol, opponent_symbol);
    }

    if (is_maximizing) {
        int best_score = INT_MIN;
        for (const auto& move : moves) {
            if (!board_state.update_board(move)) continue;

            const int score = minimax(board_state, depth - 1, false,
                                      ai_symbol, opponent_symbol, alpha, beta);
            board_state.undo_move(move);

            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
            if (alpha >= beta) break;
        }
        return best_score == INT_MIN
            ? evaluate_board(board_state, ai_symbol, opponent_symbol)
            : best_score;
    }

    int best_score = INT_MAX;
    for (const auto& move : moves) {
        if (!board_state.update_board(move)) continue;

        const int score = minimax(board_state, depth - 1, true,
                                  ai_symbol, opponent_symbol, alpha, beta);
        board_state.undo_move(move);

        best_score = std::min(best_score, score);
        beta = std::min(beta, best_score);
        if (alpha >= beta) break;
    }
    return best_score == INT_MAX
        ? evaluate_board(board_state, ai_symbol, opponent_symbol)
        : best_score;
}

std::optional<bgf::Move<char>> DiamondSmartAIPlayer::choose_move() {
    const bgf::Board<char>* raw_board = get_board_ptr();
    const auto* diamond_board = dynamic_cast<const DiamondBoard*>(raw_board);
    if (!diamond_board) {
        return std::nullopt;
    }

    auto cloned_board_base = diamond_board->clone();
    auto* cloned_board = dynamic_cast<DiamondBoard*>(cloned_board_base.get());
    if (!cloned_board) {
        return std::nullopt;
    }

    const char ai_symbol = upper_symbol(get_symbol());
    const char opponent_symbol = (ai_symbol == 'X') ? 'O' : 'X';
    const auto moves = cloned_board->get_valid_moves(ai_symbol);
    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = INT_MIN;
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        if (!cloned_board->update_board(move)) continue;

        const int score = minimax(*cloned_board, max_depth - 1, false,
                                  ai_symbol, opponent_symbol, INT_MIN, INT_MAX);
        cloned_board->undo_move(move);

        if (!best_move || score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

DiamondConsoleUI::DiamondConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
DiamondConsoleUI::setup_players() {
    const std::string name1 = prompt_player_name("Player 1 (X)");
    const bgf::PlayerType type1 = prompt_player_type("Player 1");

    const std::string name2 = prompt_player_name("Player 2 (O)");
    const bgf::PlayerType type2 = prompt_player_type("Player 2");

    auto make_player = [](const std::string& name,
                          char symbol,
                          bgf::PlayerType type) -> std::shared_ptr<bgf::Player<char>> {
        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        if (type == bgf::PlayerType::AI) {
            return std::make_shared<DiamondSmartAIPlayer>(name, symbol, 3);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, type);
    };

    return {
        make_player(name1, 'X', type1),
        make_player(name2, 'O', type2)
    };
}

std::optional<bgf::Move<char>>
DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row = -1;
    int col = -1;

    std::cout << player.get_name() << " (" << player.get_symbol() << ")"
              << " - Diamond (# is blocked, . is empty)."
              << " Enter row (0-4) and col (0-4): ";

    if (!(std::cin >> row >> col)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<char>(row, col, player.get_symbol());
}