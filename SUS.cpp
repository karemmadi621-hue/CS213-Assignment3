 
#include "SUS.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>
#include <array>
#include <memory>
#include <vector>
#include <string>

using namespace std;

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int column = move.get_y();
    const char symbol = move.get_symbol();

    if (!in_bounds(row, column) ||
        board[row][column] != BLANK ||
        (symbol != 'S' && symbol != 'U')) {
        return false;
    }

    board[row][column] = symbol;
    move_order[row][column] = n_moves + 1;
    ++n_moves;

    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int column = move.get_y();

    if (!in_bounds(row, column) ||
        board[row][column] != move.get_symbol() ||
        move_order[row][column] != n_moves) {
        return false;
    }

    board[row][column] = BLANK;
    move_order[row][column] = 0;
    --n_moves;

    return true;
}

int SUSBoard::score_for(char symbol) const {
    static const array<array<pair<int, int>, 3>, 8> lines = {{
        {{{0, 0}, {0, 1}, {0, 2}}},
        {{{1, 0}, {1, 1}, {1, 2}}},
        {{{2, 0}, {2, 1}, {2, 2}}},
        {{{0, 0}, {1, 0}, {2, 0}}},
        {{{0, 1}, {1, 1}, {2, 1}}},
        {{{0, 2}, {1, 2}, {2, 2}}},
        {{{0, 0}, {1, 1}, {2, 2}}},
        {{{0, 2}, {1, 1}, {2, 0}}}
    }};

    int score = 0;

    for (const auto& line : lines) {
        const auto first = line[0];
        const auto middle = line[1];
        const auto last = line[2];

        if (board[first.first][first.second] != 'S' ||
            board[middle.first][middle.second] != 'U' ||
            board[last.first][last.second] != 'S') {
            continue;
        }

        const pair<int, int>* latest = &first;

        if (move_order[middle.first][middle.second] >
            move_order[latest->first][latest->second]) {
            latest = &middle;
        }

        if (move_order[last.first][last.second] >
            move_order[latest->first][latest->second]) {
            latest = &last;
        }

        if (board[latest->first][latest->second] == symbol) {
            ++score;
        }
    }

    return score;
}

int SUSBoard::get_score(char symbol) const {
    return score_for(symbol);
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves != 9) return false;

    return score_for(player.get_symbol()) >
        score_for(player.get_symbol() == 'S' ? 'U' : 'S');
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves != 9) return false;

    return score_for(player.get_symbol()) <
        score_for(player.get_symbol() == 'S' ? 'U' : 'S');
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves != 9) return false;

    return score_for(player.get_symbol()) ==
        score_for(player.get_symbol() == 'S' ? 'U' : 'S');
}

unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return make_unique<SUSBoard>(*this);
}

vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    if (symbol != 'S' && symbol != 'U') return moves;

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] == BLANK) {
                moves.emplace_back(row, column, symbol);
            }
        }
    }

    return moves;
}

SUSAIPlayer::SUSAIPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {
}

optional<bgf::Move<char>> SUSAIPlayer::choose_move() {
    const bgf::Board<char>* base_board = get_board_ptr();

    if (!base_board) return nullopt;

    const auto* sus_board =
        dynamic_cast<const SUSBoard*>(base_board);

    if (!sus_board) return nullopt;

    const vector<bgf::Move<char>> moves =
        sus_board->get_valid_moves(symbol);

    if (moves.empty()) return nullopt;

    int best_gain = -1;
    optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        unique_ptr<bgf::Board<char>> simulated =
            sus_board->clone();

        if (!simulated || !simulated->update_board(move)) {
            continue;
        }

        const auto* simulated_sus =
            dynamic_cast<const SUSBoard*>(simulated.get());

        if (!simulated_sus) continue;

        const int gain =
            simulated_sus->get_score(symbol) -
            sus_board->get_score(symbol);

        if (gain > best_gain) {
            best_gain = gain;
            best_move = move;
        }
    }

    return best_move;
}

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2>
SUSConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol)
        -> shared_ptr<bgf::Player<char>> {

        const string name = prompt_player_name(label);
        const bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);

        case bgf::PlayerType::AI:
            return make_shared<SUSAIPlayer>(name, symbol);

        case bgf::PlayerType::HUMAN:
        default:
            return make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    cout << "Each player keeps the same letter for the whole game.\n";
    cout << "Player 1 uses S and Player 2 uses U.\n";

    return {
        create_player("Player S", 'S'),
        create_player("Player U", 'U')
    };
}

optional<bgf::Move<char>>
SUSConsoleUI::get_human_move(
    const bgf::Player<char>& player) {

    int row = -1;
    int column = -1;

    cout << '\n' << player.get_name()
         << " (" << player.get_symbol()
         << "), enter row and column (0 to 2): ";

    while (!(cin >> row >> column) ||
           row < 0 || row > 2 ||
           column < 0 || column > 2) {

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(
        row, column, player.get_symbol());
}