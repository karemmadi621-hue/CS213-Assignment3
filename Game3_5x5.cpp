
#include "Game3_5x5.h"

// =====================================
// BOARD 5x5
// =====================================

Board5x5::Board5x5()
    : bgf::Board<char>(5, 5, ' ') {}


int Board5x5::count_threes(char sym) const {
    int count = 0;

    int dx[] = {0, 1, 1, 1};
    int dy[] = {1, 0, 1, -1};

    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 5; c++) {

            if (board[r][c] != sym) continue;

            for (int d = 0; d < 4; d++) {
                int r2 = r + dx[d], c2 = c + dy[d];
                int r3 = r + 2 * dx[d], c3 = c + 2 * dy[d];

                if (in_bounds(r3, c3) &&
                    board[r2][c2] == sym &&
                    board[r3][c3] == sym)
                    count++;
            }
        }
    }

    return count;
}


bool Board5x5::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != ' ' || n_moves >= 24)
        return false;

    board[x][y] = move.get_symbol();
    n_moves++;

    return true;
}


bool Board5x5::is_win(const bgf::Player<char>& player) const {
    if (n_moves != 24) return false;

    char s = player.get_symbol();
    char opp = (s == 'X') ? 'O' : 'X';

    return count_threes(s) > count_threes(opp);
}


bool Board5x5::is_lose(const bgf::Player<char>& player) const {
    if (n_moves != 24) return false;

    char s = player.get_symbol();
    char opp = (s == 'X') ? 'O' : 'X';

    return count_threes(s) < count_threes(opp);
}


bool Board5x5::is_draw(const bgf::Player<char>& player) const {
    if (n_moves != 24) return false;

    char s = player.get_symbol();
    char opp = (s == 'X') ? 'O' : 'X';

    return count_threes(s) == count_threes(opp);
}


std::vector<bgf::Move<char>>
Board5x5::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    if (n_moves >= 24) return moves;

    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 5; c++) {
            if (board[r][c] == ' ')
                moves.emplace_back(r, c, symbol);
        }
    }

    return moves;
}


bool Board5x5::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != move.get_symbol())
        return false;

    board[x][y] = ' ';
    n_moves--;

    return true;
}


std::unique_ptr<bgf::Board<char>> Board5x5::clone() const {
    return std::make_unique<Board5x5>(*this);
}


// =====================================
// SMART AI - MINIMAX
// =====================================

AI5x5Player::AI5x5Player(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}


int AI5x5Player::evaluate(const Board5x5& board) const {
    char opp = (symbol == 'X') ? 'O' : 'X';

    return board.count_threes(symbol) -
           board.count_threes(opp);
}


int AI5x5Player::minimax(Board5x5& board, int depth,
                         bool maximizing, char turn) const {

    if (depth == 0 || board.get_n_moves() >= 24)
        return evaluate(board);

    char opp = (turn == 'X') ? 'O' : 'X';

    auto moves = board.get_valid_moves(turn);

    int best = maximizing ? -100000 : 100000;

    for (const auto& move : moves) {
        board.update_board(move);

        int score = minimax(board, depth - 1, !maximizing, opp);

        board.undo_move(move);

        if (maximizing)
            best = std::max(best, score);
        else
            best = std::min(best, score);
    }

    return best;
}


std::optional<bgf::Move<char>> AI5x5Player::choose_move() {

    auto copy = boardPtr->clone();

    auto* sim = dynamic_cast<Board5x5*>(copy.get());

    if (!sim) return std::nullopt;

    auto moves = sim->get_valid_moves(symbol);

    if (moves.empty()) return std::nullopt;

    int best_score = -100000;
    bgf::Move<char> best_move = moves[0];

    char opponent = (symbol == 'X') ? 'O' : 'X';

    for (const auto& move : moves) {
        sim->update_board(move);

        int score = minimax(*sim, 2, false, opponent);

        sim->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}
