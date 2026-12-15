#pragma once
#include "BoardGame_Framework.h"

class Board5x5 : public bgf::Board<char> {
public:
    Board5x5();

    int count_threes(char sym) const;

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    bool undo_move(const bgf::Move<char>& move) override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
};

class AI5x5Player : public bgf::Player<char> {
private:
    int evaluate(const Board5x5& board) const;

    int minimax(Board5x5& board, int depth,
                bool maximizing, char turn) const;

public:
    AI5x5Player(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};
