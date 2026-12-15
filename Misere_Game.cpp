 #include "Misere_Game.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>

namespace {
char normalize_symbol(char symbol) {
    return static_cast<char>(
        std::toupper(static_cast<unsigned char>(symbol))
    );
}

char other_symbol(char symbol) {
    return symbol == 'X' ? 'O' : 'X';
}
}

MisereBoard::MisereBoard()
    : bgf::Board<char>(3, 3, EMPTY_CELL) {
}

bool MisereBoard::has_three_in_a_row(char sym) const {
    for (int i = 0; i < 3; ++i) {
        if (board[i][0] == sym && board[i][1] == sym && board[i][2] == sym)
            return true;

        if (board[0][i] == sym && board[1][i] == sym && board[2][i] == sym)
            return true;
    }

    if (board[0][0] == sym && board[1][1] == sym && board[2][2] == sym)
        return true;

    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym)
        return true;

    return false;
}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    const int x = move.get_x();
    const int y = move.get_y();
    const char sym = normalize_symbol(move.get_symbol());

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

// In Misere Tic-Tac-Toe, making three in a row is a loss, not a win.
bool MisereBoard::is_win(const bgf::Player<char>& /*player*/) const {
    return false;
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return has_three_in_a_row(normalize_symbol(player.get_symbol()));
}

bool MisereBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    return n_moves == rows * columns &&
           !has_three_in_a_row('X') &&
           !has_three_in_a_row('O');
}

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    const int x = move.get_x();
    const int y = move.get_y();
    const char sym = normalize_symbol(move.get_symbol());

    if (!in_bounds(x, y))
        return false;

    // Do not erase a cell belonging to the other player.
    if (board[x][y] != sym)
        return false;

    board[x][y] = EMPTY_CELL;
    if (n_moves > 0)
        --n_moves;

    return true;
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const char sym = normalize_symbol(symbol);

    if (sym != 'X' && sym != 'O')
        return moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == EMPTY_CELL)
                moves.emplace_back(i, j, sym);
        }
    }

    return moves;
}

MisereAIPlayer::MisereAIPlayer(const std::string& name, char symbol)
    : bgf::Player<char>(name, normalize_symbol(symbol), bgf::PlayerType::AI) {
}

int MisereAIPlayer::minimax(
    const bgf::Board<char>& state,
    char current_symbol,
    char ai_symbol,
    int depth,
    int alpha,
    int beta
) const {
    /*
       current_symbol is the player who is ABOUT TO move.
       Therefore, the previous player (other_symbol(current_symbol)) made
       the last move. In Misere, that previous player loses if they formed
       three in a row.
    */
    const char previous_symbol = other_symbol(current_symbol);
    const bgf::Player<char> previous_player(
        "Previous Player", previous_symbol, bgf::PlayerType::HUMAN
    );

    if (state.is_lose(previous_player)) {
        // A loss by the AI is bad; a loss by its opponent is good.
        return previous_symbol == ai_symbol ? -10 + depth : 10 - depth;
    }

    if (state.get_n_moves() == 9)
        return 0;

    const std::vector<bgf::Move<char>> moves =
        state.get_valid_moves(current_symbol);

    if (moves.empty())
        return 0;

    const bool maximizing = (current_symbol == ai_symbol);
    int best_score = maximizing
        ? std::numeric_limits<int>::min()
        : std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        auto next_state = state.clone();
        if (!next_state || !next_state->update_board(move))
            continue;

        const int score = minimax(
            *next_state,
            other_symbol(current_symbol),
            ai_symbol,
            depth + 1,
            alpha,
            beta
        );

        if (maximizing) {
            best_score = std::max(best_score, score);
            alpha = std::max(alpha, best_score);
        } else {
            best_score = std::min(best_score, score);
            beta = std::min(beta, best_score);
        }

        if (beta <= alpha)
            break;
    }

    return best_score;
}

std::optional<bgf::Move<char>> MisereAIPlayer::choose_move() {
    const bgf::Board<char>* current_board = this->get_board_ptr();
    if (!current_board)
        return std::nullopt;

    const char ai_symbol = normalize_symbol(this->symbol);
    if (ai_symbol != 'X' && ai_symbol != 'O')
        return std::nullopt;

    const std::vector<bgf::Move<char>> moves =
        current_board->get_valid_moves(ai_symbol);
    if (moves.empty())
        return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    int alpha = std::numeric_limits<int>::min();
    const int beta = std::numeric_limits<int>::max();
    std::optional<bgf::Move<char>> best_move;
    const char opponent = other_symbol(ai_symbol);

    for (const auto& move : moves) {
        auto next_state = current_board->clone();
        if (!next_state || !next_state->update_board(move))
            continue;

        // minimax checks whether the player who just moved (the AI) lost.
        const int score = minimax(
            *next_state,
            opponent,
            ai_symbol,
            1,
            alpha,
            beta
        );

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }

        alpha = std::max(alpha, best_score);
    }

    return best_move;
}

MisereConsoleUI::MisereConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
MisereConsoleUI::setup_players() {
    const std::string name1 = prompt_player_name("Player 1 (X)");
    const bgf::PlayerType type1 = prompt_player_type("Player 1");

    const std::string name2 = prompt_player_name("Player 2 (O)");
    const bgf::PlayerType type2 = prompt_player_type("Player 2");

    auto make_player = [](
        const std::string& name,
        char symbol,
        bgf::PlayerType type
    ) -> std::shared_ptr<bgf::Player<char>> {
        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }

        if (type == bgf::PlayerType::AI) {
            return std::make_shared<MisereAIPlayer>(name, symbol);
        }

        return std::make_shared<bgf::Player<char>>(name, symbol, type);
    };

    return {
        make_player(name1, 'X', type1),
        make_player(name2, 'O', type2)
    };
}

std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(
    const bgf::Player<char>& player
) {
    int x = -1;
    int y = -1;

    std::cout << player.get_name()
              << " (" << player.get_symbol()
              << ") - avoid 3-in-a-row! Enter row (0-2) and col (0-2): ";

    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );
        return std::nullopt;
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
