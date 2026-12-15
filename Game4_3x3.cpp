#include "Game4_3x3.h"
#include <fstream>
#include <cctype>

// =====================================
// CONSTRUCTOR
// =====================================

Board3x3::Board3x3()
    : bgf::Board<char>(3, 3, ' ') {
    load_dictionary();
}


// =====================================
// LOAD DICTIONARY
// =====================================

void Board3x3::load_dictionary() {
    std::ifstream file("dic.txt");
    std::string word;

    while (file >> word) {
        if (word.length() == 3) {
            for (char& ch : word)
                ch = static_cast<char>(
                    std::tolower(static_cast<unsigned char>(ch))
                );

            dictionary.insert(word);
        }
    }
}


// =====================================
// CHECK WORD
// =====================================

bool Board3x3::valid_word(char a, char b, char c) const {
    std::string word;

    word += static_cast<char>(std::tolower(static_cast<unsigned char>(a)));
    word += static_cast<char>(std::tolower(static_cast<unsigned char>(b)));
    word += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    return dictionary.count(word) > 0;
}


// =====================================
// UPDATE BOARD
// =====================================

bool Board3x3::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != ' ' ||
        !std::isalpha(static_cast<unsigned char>(letter)))
        return false;

    board[x][y] = letter;
    n_moves++;

    return true;
}


// =====================================
// CHECK WIN
// =====================================

bool Board3x3::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 3) return false;

    for (int r = 0; r < 3; r++) {
        if (valid_word(board[r][0], board[r][1], board[r][2]))
            return true;
    }

    for (int c = 0; c < 3; c++) {
        if (valid_word(board[0][c], board[1][c], board[2][c]))
            return true;
    }

    if (valid_word(board[0][0], board[1][1], board[2][2]))
        return true;

    if (valid_word(board[0][2], board[1][1], board[2][0]))
        return true;

    return false;
}


// =====================================
// CHECK DRAW
// =====================================

bool Board3x3::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9;
}


// =====================================
// GET VALID MOVES
// =====================================

std::vector<bgf::Move<char>>
Board3x3::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            if (board[r][c] == ' ')
                moves.emplace_back(r, c, symbol);
        }
    }

    return moves;
}


// =====================================
// UNDO MOVE
// =====================================

bool Board3x3::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != move.get_symbol())
        return false;

    board[x][y] = ' ';
    n_moves--;

    return true;
}


// =====================================
// CLONE BOARD
// =====================================

std::unique_ptr<bgf::Board<char>> Board3x3::clone() const {
    return std::make_unique<Board3x3>(*this);
}

