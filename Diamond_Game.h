#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class DiamondBoard : public bgf::Board<char> {
public:
    static constexpr char EMPTY_CELL = '.';
    static constexpr char BLOCKED_CELL = '#';
    static constexpr int MAX_DIAMOND_MOVES = 13;

private:
    using Cell = std::pair<int, int>;
    using Line = std::vector<Cell>;

    std::vector<Line> lines_of_three;
    std::vector<Line> lines_of_four;

    void build_lines();
    bool line_matches_symbol(const Line& line, char sym) const;
    bool are_different_directions(const Line& a, const Line& b) const;
    int shared_cell_count(const Line& a, const Line& b) const;

public:
    DiamondBoard();

    static bool is_in_diamond(int x, int y);

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondSmartAIPlayer : public bgf::Player<char> {
private:
    int max_depth;

    int evaluate_board(const DiamondBoard& board_state, char ai_sym, char opp_sym) const;
    int minimax(DiamondBoard& board_state,
                int depth,
                bool is_maximizing,
                char ai_sym,
                char opp_sym,
                int alpha,
                int beta) const;

public:
    DiamondSmartAIPlayer(std::string name, char symbol, int search_depth = 3);

    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};