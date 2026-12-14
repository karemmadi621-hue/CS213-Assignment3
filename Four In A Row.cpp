#include "Four_In_A_Row.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <utility>
using namespace std;

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {}
bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int column = move.get_y();
    const char symbol = move.get_symbol();
    if (!in_bounds(row, column) || board[row][column] != BLANK ||
        (symbol != 'X' && symbol != 'O')) {
        return false;
    }
    int lowest_empty_row = rows - 1;
    while (lowest_empty_row >= 0 && board[lowest_empty_row][column] != BLANK) {
        --lowest_empty_row;
    }
    if (row != lowest_empty_row) return false;

    board[row][column] = symbol;
    ++n_moves;
    return true;
}
bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int column = move.get_y();
    if (!in_bounds(row, column) || board[row][column] != move.get_symbol()) {
        return false;
    }
    for (int above = 0; above < row; ++above) {
        if (board[above][column] != BLANK) return false;
    }

    board[row][column] = BLANK;
    --n_moves;
    return true;
}
bool FourInARowBoard::has_four(char symbol, int row, int column) const {
    static const array<pair<int, int>, 4> directions = {{
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    }};

    for (const auto& direction : directions) {
        int count = 1;
        for (int sign : {-1, 1}) {
            int next_row = row + sign * direction.first;
            int next_column = column + sign * direction.second;
            while (in_bounds(next_row, next_column) &&
                   board[next_row][next_column] == symbol) {
                ++count;
                next_row += sign * direction.first;
                next_column += sign * direction.second;
            }
        }
        if (count >= 4) return true;
    }
    return false;
}
bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    const char symbol = player.get_symbol();
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] == symbol && has_four(symbol, row, column)) {
                return true;
            }
        }
    }
    return false;
}
bool FourInARowBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == rows * columns;
}

unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return make_unique<FourInARowBoard>(*this);
}

vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    moves.reserve(columns);
    if (symbol != 'X' && symbol != 'O') return moves;
    for (int column = 0; column < columns; ++column) {
        for (int row = rows - 1; row >= 0; --row) {
            if (board[row][column] == BLANK) {
                moves.emplace_back(row, column, symbol);
                break;
            }
        }
    }
    return moves;
}
FourInARowAIPlayer::FourInARowAIPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {}
optional<bgf::Move<char>> FourInARowAIPlayer::choose_move() {
    const bgf::Board<char>* base_board = get_board_ptr();
    if (!base_board) return nullopt;

    const auto* game_board = dynamic_cast<const FourInARowBoard*>(base_board);
    if (!game_board) return nullopt;
    const vector<bgf::Move<char>> moves = game_board->get_valid_moves(symbol);
    if (moves.empty()) return nullopt;
    const char opponent_symbol = symbol == 'X' ? 'O' : 'X';
    bgf::Player<char> self_probe(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe("Opponent", opponent_symbol, bgf::PlayerType::HUMAN);
    int best_score = numeric_limits<int>::min();
    optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        unique_ptr<bgf::Board<char>> simulated = game_board->clone();
        if (!simulated || !simulated->update_board(move)) continue;
        int score = 0;
        if (simulated->is_win(self_probe)) {
            score += 1000;
        } else {
            const vector<bgf::Move<char>> opponent_moves =
                simulated->get_valid_moves(opponent_symbol);
            bool opponent_can_win = false;
            for (const auto& opponent_move : opponent_moves) {
                if (simulated->update_board(opponent_move)) {
                    opponent_can_win = simulated->is_win(opponent_probe);
                    simulated->undo_move(opponent_move);
                    if (opponent_can_win) break;
                }
            }
            if (opponent_can_win) score -= 100;
        }
        score += 6 - abs(move.get_y() - 3);
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(2) {}

array<shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol)
        -> shared_ptr<bgf::Player<char>> {
        const string player_name = prompt_player_name(label);
        const bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(player_name, symbol);
        case bgf::PlayerType::AI:
            return make_shared<FourInARowAIPlayer>(player_name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return make_shared<bgf::Player<char>>(
                player_name, symbol, bgf::PlayerType::HUMAN);
        }
    };
    return { create_player("Player X", 'X'), create_player("Player O", 'O') };
}

optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(
    const bgf::Player<char>& player) {
    int column = -1;
    cout << '\n' << player.get_name() << " (" << player.get_symbol()
         << "), choose a column (0 to 6): ";

    while (!(cin >> column) || column < 0 || column > 6) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Choose a column between 0 and 6: ";
    }
    const auto* game_board = dynamic_cast<const FourInARowBoard*>(
        player.get_board_ptr());
    if (!game_board) return nullopt;
    const vector<bgf::Move<char>> moves =
        game_board->get_valid_moves(player.get_symbol());
    for (const auto& move : moves) {
        if (move.get_y() == column) return move;
    }
    return nullopt;
}
