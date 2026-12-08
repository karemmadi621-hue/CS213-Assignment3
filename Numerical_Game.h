#pragma once

#include "BoardGame_Framework.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <set>
#include <string>
#include <vector>

class NumericalBoard : public bgf::Board<int> {
private:
    std::set<int> used_numbers;

    static bool is_odd_number(int num) {
        return num == 1 || num == 3 || num == 5 || num == 7 || num == 9;
    }

    static bool is_even_number(int num) {
        return num == 2 || num == 4 || num == 6 || num == 8;
    }

    bool line_sums_to_15(int a, int b, int c) const {
        return (a != 0 && b != 0 && c != 0) && (a + b + c == 15);
    }

public:
    NumericalBoard() : bgf::Board<int>(3, 3, 0) {}

    bool update_board(const bgf::Move<int>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        int val = move.get_symbol();

        if (!in_bounds(x, y)) return false;
        if (board[x][y] != 0) return false;

        // Player 1 uses odd numbers (1, 3, 5, 7, 9), Player 2 uses even numbers (2, 4, 6, 8)
        bool valid_parity = (n_moves % 2 == 0) ? is_odd_number(val) : is_even_number(val);
        if (!valid_parity) return false;

        if (used_numbers.count(val)) return false;

        board[x][y] = val;
        used_numbers.insert(val);
        ++n_moves;
        return true;
    }

    bool is_win(const bgf::Player<int>& /*player*/) const override {
        
        for (int i = 0; i < 3; ++i) {
            if (line_sums_to_15(board[i][0], board[i][1], board[i][2])) return true;
            if (line_sums_to_15(board[0][i], board[1][i], board[2][i])) return true;
        }

        
        if (line_sums_to_15(board[0][0], board[1][1], board[2][2])) return true;
        if (line_sums_to_15(board[0][2], board[1][1], board[2][0])) return true;

        return false;
    }

    bool is_draw(const bgf::Player<int>& player) const override {
        return (n_moves == 9) && !is_win(player);
    }

    std::vector<bgf::Move<int>> get_valid_moves(int /*symbol*/) const override {
        std::vector<bgf::Move<int>> moves;
        std::vector<int> pool = (n_moves % 2 == 0)
            ? std::vector<int>{1, 3, 5, 7, 9}
            : std::vector<int>{2, 4, 6, 8};

        std::vector<int> available;
        for (int n : pool) {
            if (!used_numbers.count(n)) available.push_back(n);
        }

        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == 0) {
                    for (int n : available) {
                        moves.emplace_back(i, j, n);
                    }
                }
            }
        }
        return moves;
    }

    std::unique_ptr<bgf::Board<int>> clone() const override {
        return std::make_unique<NumericalBoard>(*this);
    }
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI() : bgf::ConsoleUI<int>(3) {}

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override {
        std::string name1 = prompt_player_name("Player 1 (Odd: 1,3,5,7,9)");
        bgf::PlayerType type1 = prompt_player_type("Player 1");

        std::string name2 = prompt_player_name("Player 2 (Even: 2,4,6,8)");
        bgf::PlayerType type2 = prompt_player_type("Player 2");

        auto make_player = [](const std::string& name, int sym, bgf::PlayerType type) -> std::shared_ptr<bgf::Player<int>> {
            if (type == bgf::PlayerType::RANDOM) {
                return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
            }
            return std::make_shared<bgf::Player<int>>(name, sym, type);
        };

        return {
            make_player(name1, 1, type1),
            make_player(name2, 2, type2)
        };
    }

    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override {
        int x = -1, y = -1, num = -1;
        bool is_p1 = (player.get_symbol() == 1);

        std::cout << player.get_name()
                  << " (" << (is_p1 ? "Odd: 1,3,5,7,9" : "Even: 2,4,6,8") << ")"
                  << " - enter row (0-2), col (0-2), and number: ";

        if (!(std::cin >> x >> y >> num)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }

        return bgf::Move<int>(x, y, num);
    }
};