 #include "Misere_Game.h"

#include <cctype>
#include <iostream>
#include <limits>
#include <algorithm>

 
MisereBoard::MisereBoard()
    : bgf::Board<char>(3, 3, EMPTY_CELL) {
}

 
bool MisereBoard::has_three_in_a_row(char sym) const {

    for (int i = 0; i < 3; ++i) {

        if (board[i][0] == sym &&
            board[i][1] == sym &&
            board[i][2] == sym)
            return true;

        if (board[0][i] == sym &&
            board[1][i] == sym &&
            board[2][i] == sym)
            return true;
    }

    if (board[0][0] == sym &&
        board[1][1] == sym &&
        board[2][2] == sym)
        return true;

    if (board[0][2] == sym &&
        board[1][1] == sym &&
        board[2][0] == sym)
        return true;

    return false;
}

 
bool MisereBoard::update_board(
    const bgf::Move<char>& move) {

    int x = move.get_x();
    int y = move.get_y();

    char sym = static_cast<char>(
        std::toupper(
            static_cast<unsigned char>(move.get_symbol())
        )
    );

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] != EMPTY_CELL)
        return false;

    if (sym != 'X' && sym != 'O')
        return false;

    board[x][y] = sym;
    ++n_moves;

    return true;
}

 
bool MisereBoard::is_win(
    const bgf::Player<char>& player) const {

    return false;
}

 
bool MisereBoard::is_lose(
    const bgf::Player<char>& player) const {

    char sym = static_cast<char>(
        std::toupper(
            static_cast<unsigned char>(player.get_symbol())
        )
    );

    return has_three_in_a_row(sym);
}

 
bool MisereBoard::is_draw(
    const bgf::Player<char>& player) const {

    return n_moves == rows * columns &&
           !has_three_in_a_row('X') &&
           !has_three_in_a_row('O');
}

 
bool MisereBoard::undo_move(
    const bgf::Move<char>& move) {

    int x = move.get_x();
    int y = move.get_y();

    char sym = static_cast<char>(
        std::toupper(
            static_cast<unsigned char>(move.get_symbol())
        )
    );

    if (!in_bounds(x, y))
        return false;

    if (board[x][y] != sym)
        return false;

    board[x][y] = EMPTY_CELL;

    if (n_moves > 0)
        --n_moves;

    return true;
}
 
std::unique_ptr<bgf::Board<char>>
MisereBoard::clone() const {

    return std::make_unique<MisereBoard>(*this);
}
 
std::vector<bgf::Move<char>>
MisereBoard::get_valid_moves(char symbol) const {

    std::vector<bgf::Move<char>> moves;

    char sym = static_cast<char>(
        std::toupper(
            static_cast<unsigned char>(symbol)
        )
    );

    if (sym != 'X' && sym != 'O')
        return moves;

    for (int i = 0; i < rows; ++i) {

        for (int j = 0; j < columns; ++j) {

            if (board[i][j] == EMPTY_CELL) {
                moves.emplace_back(i, j, sym);
            }
        }
    }

    return moves;
}

 

MisereAIPlayer::MisereAIPlayer(
    const std::string& name,
    char symbol
)
    : bgf::Player<char>(
        name,
        symbol,
        bgf::PlayerType::AI
    ) {
}

 
int MisereAIPlayer::minimax(
    const bgf::Board<char>& state,
    char current_symbol,
    char ai_symbol,
    int depth
) const {

    bgf::Player<char> current_player(
        "Current Player",
        current_symbol,
        bgf::PlayerType::HUMAN
    );

     
    if (state.is_lose(current_player)) {

        if (current_symbol == ai_symbol)
            return -10 + depth;

        return 10 - depth;
    }

    // Draw
    if (state.get_n_moves() == 9)
        return 0;

    std::vector<bgf::Move<char>> moves =
        state.get_valid_moves(current_symbol);

    if (moves.empty())
        return 0;

    char opponent =
        (current_symbol == 'X') ? 'O' : 'X';

    bool maximizing = (current_symbol == ai_symbol);

    int best_score = maximizing
        ? std::numeric_limits<int>::min()
        : std::numeric_limits<int>::max();

    for (const auto& move : moves) {

        auto next_state = state.clone();

        if (!next_state)
            continue;

        if (!next_state->update_board(move))
            continue;

        int score = minimax(
            *next_state,
            opponent,
            ai_symbol,
            depth + 1
        );

        if (maximizing)
            best_score = std::max(best_score, score);
        else
            best_score = std::min(best_score, score);
    }

    return best_score;
}

 
std::optional<bgf::Move<char>>
MisereAIPlayer::choose_move() {

    const bgf::Board<char>* current_board =
        this->get_board_ptr();

    if (!current_board)
        return std::nullopt;

    char ai_symbol = static_cast<char>(
        std::toupper(
            static_cast<unsigned char>(this->symbol)
        )
    );

    std::vector<bgf::Move<char>> moves =
        current_board->get_valid_moves(ai_symbol);

    if (moves.empty())
        return std::nullopt;

    char opponent =
        (ai_symbol == 'X') ? 'O' : 'X';

    int best_score = std::numeric_limits<int>::min();

    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {

        auto next_state = current_board->clone();

        if (!next_state)
            continue;

        if (!next_state->update_board(move))
            continue;

        bgf::Player<char> ai_player(
            "AI",
            ai_symbol,
            bgf::PlayerType::HUMAN
        );

        int score;

        if (next_state->is_lose(ai_player)) {

            score = -10;

        }
        else if (next_state->get_n_moves() == 9) {

            score = 0;

        }
        else {

            score = minimax(
                *next_state,
                opponent,
                ai_symbol,
                1
            );
        }

        if (score > best_score) {

            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

 

MisereConsoleUI::MisereConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}
 
std::array<std::shared_ptr<bgf::Player<char>>, 2>
MisereConsoleUI::setup_players() {

    std::string name1 =
        prompt_player_name("Player 1 (X)");

    bgf::PlayerType type1 =
        prompt_player_type("Player 1");

    std::string name2 =
        prompt_player_name("Player 2 (O)");

    bgf::PlayerType type2 =
        prompt_player_type("Player 2");

    auto make_player = [](
        const std::string& name,
        char sym,
        bgf::PlayerType type
    ) -> std::shared_ptr<bgf::Player<char>> {

        if (type == bgf::PlayerType::RANDOM) {

            return std::make_shared<
                bgf::RandomPlayer<char>
            >(name, sym);
        }

        if (type == bgf::PlayerType::AI) {

            return std::make_shared<
                MisereAIPlayer
            >(name, sym);
        }

        return std::make_shared<
            bgf::Player<char>
        >(name, sym, type);
    };

    return {
        make_player(name1, 'X', type1),
        make_player(name2, 'O', type2)
    };
}

// Get human move
std::optional<bgf::Move<char>>
MisereConsoleUI::get_human_move(
    const bgf::Player<char>& player
) {

    int x = -1;
    int y = -1;

    std::cout
        << player.get_name()
        << " (" << player.get_symbol()
        << ") - avoid 3-in-a-row! "
        << "Enter row (0-2) and col (0-2): ";

    if (!(std::cin >> x >> y)) {

        std::cin.clear();

        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(),
            '\n'
        );

        return std::nullopt;
    }

    return bgf::Move<char>(
        x,
        y,
        player.get_symbol()
    );
}