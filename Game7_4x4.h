#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FourByFourBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    bool has_three(char symbol) const;

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourByFourAI : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate(const FourByFourBoard& board) const;
    int minimax(FourByFourBoard& board, int depth, int alpha, int beta, bool maximizing) const;

public:
    FourByFourAI(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
