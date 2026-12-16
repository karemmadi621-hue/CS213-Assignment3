#include "Memory XO Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

using namespace std;

MemoryXOBoard::MemoryXOBoard()
    : bgf::Board<char>(3, 3, BLANK) {}
bool MemoryXOBoard::update_board(const bgf::Move<char>& move) {
    const int x = move.get_x();
    const int y = move.get_y();
    const char symbol = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] != BLANK ||
        (symbol != 'X' && symbol != 'O')) {
        return false;
    }
    board[x][y] = symbol;
    ++n_moves;
    return true;
}

bool MemoryXOBoard::undo_move(const bgf::Move<char>& move) {
    const int x = move.get_x();
    const int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK ||
        board[x][y] != move.get_symbol()) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}
bool MemoryXOBoard::is_win(const bgf::Player<char>& player) const {
    const char symbol = player.get_symbol();
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) ||
            (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol)) {
            return true;
        }
    }
    return (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) ||
           (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol);
}
bool MemoryXOBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9;
}
unique_ptr<bgf::Board<char>> MemoryXOBoard::clone() const {
    return make_unique<MemoryXOBoard>(*this);
}
vector<bgf::Move<char>> MemoryXOBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (board[row][column] == BLANK) {
                moves.emplace_back(row, column, symbol);
            }
        }
    }
    return moves;
}
vector<vector<char>> MemoryXOBoard::get_display_matrix() const {
    vector<vector<char>> display = board;
    for (auto& row : display) {
        for (char& cell : row) {
            if (cell != BLANK) {
                cell = HIDDEN;
            }
        }
    }
    return display;
}
MemoryXOMinimaxPlayer::MemoryXOMinimaxPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {}
char MemoryXOMinimaxPlayer::opponent_symbol() const {
    return symbol == 'X' ? 'O' : 'X';
}

int MemoryXOMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board, int depth, bool maximizing) const {
    bgf::Player<char> self_probe(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opponent_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    const char move_symbol = maximizing ? symbol : opponent_symbol();
    const auto moves = sim_board.get_valid_moves(move_symbol);

    if (maximizing) {
        int best_score = numeric_limits<int>::min();
        for (const auto& move : moves) {
            if (!sim_board.update_board(move)) continue;
            best_score = max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }

    int best_score = numeric_limits<int>::max();
    for (const auto& move : moves) {
        if (!sim_board.update_board(move)) continue;
        best_score = min(best_score, minimax(sim_board, depth + 1, true));
        sim_board.undo_move(move);
    }
    return best_score;
}

optional<bgf::Move<char>> MemoryXOMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board_ptr = get_board_ptr();
    if (!board_ptr) return nullopt;

    unique_ptr<bgf::Board<char>> sim_board = board_ptr->clone();
    if (!sim_board) return nullopt;

    const auto candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty()) return nullopt;

    int best_score = numeric_limits<int>::min();
    optional<bgf::Move<char>> best_move;
    for (const auto& move : candidates) {
        if (!sim_board->update_board(move)) continue;
        const int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

MemoryXOConsoleUI::MemoryXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2>
MemoryXOConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol)
        -> shared_ptr<bgf::Player<char>> {
        const string name = prompt_player_name(label);
        const bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return make_shared<MemoryXOMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return { create_player("Player X", 'X'), create_player("Player O", 'O') };
}

optional<bgf::Move<char>> MemoryXOConsoleUI::get_human_move(
    const bgf::Player<char>& player) {
    int row = -1;
    int column = -1;

    cout << '\n' << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 2): ";

    while (!(cin >> row >> column) || row < 0 || row > 2 ||
           column < 0 || column > 2) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(row, column, player.get_symbol());
}
