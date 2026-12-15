#pragma once
#include "BoardGame_Framework.h"
#include <set>
#include <string>

class Board3x3 : public bgf::Board<char> {
private:
    std::set<std::string> dictionary;

    void load_dictionary();

    bool valid_word(char a, char b, char c) const;

public:
    Board3x3();

    bool update_board(const bgf::Move<char>& move) override;

    bool is_win(const bgf::Player<char>& player) const override;

    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    bool undo_move(const bgf::Move<char>& move) override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
};
