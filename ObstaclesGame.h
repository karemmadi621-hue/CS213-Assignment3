#pragma once

#include "BoardGame_Framework.h"

// Game 10: Obstacles Tic-Tac-Toe
// '#' represents a blocked cell and ' ' represents an empty cell.
class ObstaclesBoard : public bgf::Board<char> {
private:
    int moves_in_round;
    void add_random_obstacles();
    bool has_four(char symbol) const;

public:
    ObstaclesBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
