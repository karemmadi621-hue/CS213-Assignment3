#include "BoardGame_Framework.h"
#include "Game3_5x5.h"
#include "Game4_3x3.h"
#include "Game7_4x4.h"
#include "Game8_Pyramid.h"
#include "ObstaclesGame.h"
#include "Memory_XO_Game.h"
#include "Numerical_Game.h"
#include "XO_Game.h"
#include "Diamond_Game.h"
#include "Four_In_A_Row.h"
#include "Misere_Game.h"
#include "SUS_Game.h"
#include <iostream>
#include <memory>
#include <random>
#include <limits>

using namespace std;

// =====================================
// RANDOM WORD PLAYER
// =====================================

class RandomWordPlayer : public bgf::Player<char> {
private:
    mt19937 rng{ random_device{}() };

public:
    RandomWordPlayer(string name)
        : bgf::Player<char>(name, 'R', bgf::PlayerType::RANDOM) {}

    optional<bgf::Move<char>> choose_move() override {
        const auto* board = get_board_ptr();

        if (!board) return nullopt;

        auto moves = board->get_valid_moves('R');

        if (moves.empty()) return nullopt;

        uniform_int_distribution<int> cellDist(0, moves.size() - 1);
        uniform_int_distribution<int> letterDist(0, 25);

        auto move = moves[cellDist(rng)];
        char letter = 'A' + letterDist(rng);

        return bgf::Move<char>(move.get_x(), move.get_y(), letter);
    }
};

// =====================================
// UI FOR 5x5 AND WORD
// =====================================

class ConsoleGameUI : public bgf::ConsoleUI<char> {
private:
    bool wordGame;

public:
    ConsoleGameUI(bool word = false)
        : bgf::ConsoleUI<char>(3), wordGame(word) {}

    array<shared_ptr<bgf::Player<char>>, 2>
    setup_players() override {
        return {};
    }

    optional<bgf::Move<char>>
    get_human_move(const bgf::Player<char>& player) override {
        int row, col;
        char symbol = player.get_symbol();

        cout << player.get_name() << "'s turn\n";
        cout << "Enter row and column: ";

        if (!(cin >> row >> col)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return nullopt;
        }

        if (wordGame) {
            cout << "Enter a letter: ";

            if (!(cin >> symbol)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                return nullopt;
            }
        }

        return bgf::Move<char>(row, col, symbol);
    }
};

// =====================================
// UI FOR OBSTACLES
// =====================================

class ObstaclesConsoleUI : public bgf::ConsoleUI<char> {
public:
    ObstaclesConsoleUI() : bgf::ConsoleUI<char>(6) {}

    array<shared_ptr<bgf::Player<char>>, 2>
    setup_players() override {
        return {};
    }

    optional<bgf::Move<char>>
    get_human_move(const bgf::Player<char>& player) override {
        int row, col;

        cout << player.get_name() << "'s turn ("
             << player.get_symbol() << ")\n";

        cout << "Enter row and column (0-5): ";

        if (!(cin >> row >> col)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return nullopt;
        }

        return bgf::Move<char>(row, col, player.get_symbol());
    }
};

// =====================================
// GAME 1: 5x5
// =====================================

void play_5x5() {
    int mode;
    string name1, name2;

    cout << "\n1. Human vs Human\n";
    cout << "2. Human vs Random\n";
    cout << "3. Human vs Smart AI\n";
    cout << "Choose mode: ";
    cin >> mode;

    if (mode < 1 || mode > 3) return;

    cout << "Player 1 name: ";
    cin >> name1;

    cout << "Player 2 name: ";
    if (mode == 1) cin >> name2;
    else name2 = (mode == 2 ? "Computer" : "Smart AI");

    auto board = make_shared<Board5x5>();

    array<shared_ptr<bgf::Player<char>>, 2> players;

    players[0] = make_shared<bgf::Player<char>>(
        name1, 'X', bgf::PlayerType::HUMAN
    );

    if (mode == 1) {
        players[1] = make_shared<bgf::Player<char>>(
            name2, 'O', bgf::PlayerType::HUMAN
        );
    }
    else if (mode == 2) {
        players[1] = make_shared<bgf::RandomPlayer<char>>(
            name2, 'O'
        );
    }
    else {
        players[1] = make_shared<AI5x5Player>(
            name2, 'O'
        );
    }

    auto ui = make_shared<ConsoleGameUI>();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// =====================================
// GAME 2: WORD TIC TAC TOE
// =====================================

void play_word() {
    int mode;
    string name1, name2;

    cout << "\n1. Human vs Human\n";
    cout << "2. Human vs Random Computer\n";
    cout << "Choose mode: ";
    cin >> mode;

    if (mode < 1 || mode > 2) return;

    cout << "Player 1 name: ";
    cin >> name1;

    cout << "Player 2 name: ";
    if (mode == 1) cin >> name2;
    else name2 = "Computer";

    auto board = make_shared<Board3x3>();

    array<shared_ptr<bgf::Player<char>>, 2> players;

    players[0] = make_shared<bgf::Player<char>>(
        name1, 'X', bgf::PlayerType::HUMAN
    );

    if (mode == 1) {
        players[1] = make_shared<bgf::Player<char>>(
            name2, 'O', bgf::PlayerType::HUMAN
        );
    }
    else {
        players[1] = make_shared<RandomWordPlayer>(name2);
    }

    auto ui = make_shared<ConsoleGameUI>(true);
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// =====================================
// GAME 3: 4x4
// =====================================

void play_4x4() {
    auto ui = make_shared<FourByFourConsoleUI>();
    auto board = make_shared<FourByFourBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// =====================================
// GAME 4: PYRAMID
// =====================================

void play_pyramid() {
    auto ui = make_shared<PyramidConsoleUI>();
    auto board = make_shared<PyramidBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// =====================================
// GAME 5: OBSTACLES
// =====================================

void play_obstacles() {
    int mode;
    string name1, name2;

    cout << "\n1. Human vs Human\n";
    cout << "2. Human vs Random Computer\n";
    cout << "Choose mode: ";
    cin >> mode;

    if (mode < 1 || mode > 2) return;

    cout << "Player 1 name: ";
    cin >> name1;

    cout << "Player 2 name: ";
    if (mode == 1) cin >> name2;
    else name2 = "Computer";

    auto board = make_shared<ObstaclesBoard>();

    array<shared_ptr<bgf::Player<char>>, 2> players;

    players[0] = make_shared<bgf::Player<char>>(
        name1, 'X', bgf::PlayerType::HUMAN
    );

    if (mode == 1) {
        players[1] = make_shared<bgf::Player<char>>(
            name2, 'O', bgf::PlayerType::HUMAN
        );
    }
    else {
        players[1] = make_shared<bgf::RandomPlayer<char>>(
            name2, 'O'
        );
    }

    auto ui = make_shared<ObstaclesConsoleUI>();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// =====================================
// GAME 6: MEMORY X-O
// =====================================

void play_memory_xo() {
    auto ui = make_shared<MemoryXOConsoleUI>();
    auto board = make_shared<MemoryXOBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// =====================================
// GAME 7: NUMERICAL TIC TAC TOE
// =====================================

void play_numerical() {
    auto ui = make_shared<NumericalConsoleUI>();
    auto board = make_shared<NumericalBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

// =====================================
// GAME 8: CLASSIC X-O (3x3)
// =====================================

void play_xo() {
    auto ui = make_shared<XOConsoleUI>();
    auto board = make_shared<XOBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// =====================================
// GAME 9: DIAMOND
// =====================================

void play_diamond() {
    auto ui = make_shared<DiamondConsoleUI>();
    auto board = make_shared<DiamondBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// =====================================
// GAME 10: FOUR IN A ROW
// =====================================

void play_four_in_a_row() {
    auto ui = make_shared<FourInARowConsoleUI>();
    auto board = make_shared<FourInARowBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// =====================================
// GAME 11: MISERE TIC TAC TOE
// =====================================

void play_misere() {
    auto ui = make_shared<MisereConsoleUI>();
    auto board = make_shared<MisereBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// =====================================
// GAME 12: SUS
// =====================================

void play_sus() {
    auto ui = make_shared<SUSConsoleUI>();
    auto board = make_shared<SUSBoard>();

    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

// =====================================
// MAIN MENU
// =====================================

int main() {
    int choice;

    while (true) {
        cout << "\n========== BOARD GAMES ==========\n";
        cout << "1. 5x5 Tic Tac Toe\n";
        cout << "2. Word Tic Tac Toe\n";
        cout << "3. 4x4 Tic Tac Toe\n";
        cout << "4. Pyramid Tic Tac Toe\n";
        cout << "5. Obstacles Tic Tac Toe\n";
        cout << "6. Memory X-O\n";
        cout << "7. Numerical Tic Tac Toe\n";
        cout << "8. Classic X-O\n";
        cout << "9. Diamond Tic Tac Toe\n";
        cout << "10. Four In A Row\n";
        cout << "11. Misere Tic Tac Toe\n";
        cout << "12. SUS\n";
        cout << "0. Exit\n";
        cout << "Choose game: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        switch (choice) {
            case 1: play_5x5(); break;
            case 2: play_word(); break;
            case 3: play_4x4(); break;
            case 4: play_pyramid(); break;
            case 5: play_obstacles(); break;
            case 6: play_memory_xo(); break;
            case 7: play_numerical(); break;
            case 8: play_xo(); break;
            case 9: play_diamond(); break;
            case 10: play_four_in_a_row(); break;
            case 11: play_misere(); break;
            case 12: play_sus(); break;
            case 0:
                cout << "Goodbye!\n";
                return 0;
            default:
                cout << "Invalid choice!\n";
        }
    }
}
