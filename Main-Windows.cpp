#include "Main-Windows.h"

#include "BoardGame_Framework.h"
#include "Game3_5x5.h"
#include "Game4_3x3.h"
#include "Game7_4x4.h"
#include "Game8_Pyramid.h"
#include "ObstaclesGame.h"
#include "Memory XO game.H"
#include "Numerical_Game.h"
#include "XO_Game.h"
#include "Diamond_Game.h"
#include "Four In A Row.h"
#include "Misere_Game.h"
#include "SUS.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <memory>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using namespace std;

enum GameKind {
    GAME_5X5,
    GAME_WORD,
    GAME_4X4,
    GAME_PYRAMID,
    GAME_OBSTACLES,
    GAME_MEMORY_XO,
    GAME_NUMERICAL,
    GAME_XO,
    GAME_DIAMOND,
    GAME_FOUR_IN_A_ROW,
    GAME_MISERE,
    GAME_SUS
};

enum class ClickResult {
    Rejected,
    OriginSelected,
    MoveSubmitted
};

class RandomWordPlayer : public bgf::Player<char> {
private:
    mt19937 rng{ random_device{}() };

public:
    explicit RandomWordPlayer(string name)
        : bgf::Player<char>(move(name), 'R', bgf::PlayerType::RANDOM) {}

    optional<bgf::Move<char>> choose_move() override {
        const bgf::Board<char>* board = get_board_ptr();
        if (!board) return nullopt;

        const vector<bgf::Move<char>> moves = board->get_valid_moves('R');
        if (moves.empty()) return nullopt;

        uniform_int_distribution<int> cell_distribution(
            0, static_cast<int>(moves.size()) - 1);
        uniform_int_distribution<int> letter_distribution(0, 25);
        const auto& move = moves[cell_distribution(rng)];
        const char letter = static_cast<char>('A' + letter_distribution(rng));
        return bgf::Move<char>(move.get_x(), move.get_y(), letter);
    }
};

class GameSessionBase {
public:
    virtual ~GameSessionBase() = default;
    virtual int rows() const = 0;
    virtual int columns() const = 0;
    virtual string cell_text(int row, int column) const = 0;
    virtual bool cell_enabled(int row, int column) const = 0;
    virtual ClickResult click_cell(int row, int column, const string& extra) = 0;
    virtual bool game_over() const = 0;
    virtual string status_text() const = 0;
    virtual optional<pair<int, int>> selected_origin() const = 0;
};

template <typename T>
class GameSession : public GameSessionBase {
private:
    shared_ptr<bgf::Board<T>> board;
    unique_ptr<bgf::GameEngine<T>> engine;
    GameKind kind;
    optional<pair<int, int>> selectedFrom;

    vector<bgf::Move<T>> legal_moves() const {
        return board->get_valid_moves(engine->get_current_player().get_symbol());
    }

    bool is_origin(const bgf::Move<T>& move, int row, int column) const {
        if (!move.has_origin()) return false;
        const auto origin = move.get_origin();
        return origin && origin->first == row && origin->second == column;
    }

    void advance_computer_turns() {
        while (engine->get_status() == bgf::GameStatus::IN_PROGRESS &&
               engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
            if (!engine->step_ai()) break;
        }
    }

    bool submit(const bgf::Move<T>& move) {
        if (!engine->submit_move(move)) return false;
        selectedFrom.reset();
        advance_computer_turns();
        return true;
    }

    bool cell_has_move(int row, int column) const {
        const auto moves = legal_moves();

        if (kind == GAME_FOUR_IN_A_ROW) {
            return any_of(moves.begin(), moves.end(), [column](const auto& move) {
                return move.get_y() == column;
            });
        }

        if (kind == GAME_4X4) {
            if (selectedFrom) {
                const bool isDestination = any_of(
                    moves.begin(), moves.end(), [&](const auto& move) {
                        return is_origin(move, selectedFrom->first, selectedFrom->second) &&
                               move.get_x() == row && move.get_y() == column;
                    });
                const bool isAnotherSource = any_of(
                    moves.begin(), moves.end(), [&](const auto& move) {
                        return is_origin(move, row, column);
                    });
                return isDestination || isAnotherSource;
            }
            return any_of(moves.begin(), moves.end(), [&](const auto& move) {
                return is_origin(move, row, column);
            });
        }

        return any_of(moves.begin(), moves.end(), [&](const auto& move) {
            return move.get_x() == row && move.get_y() == column;
        });
    }

public:
    GameSession(shared_ptr<bgf::Board<T>> gameBoard,
                array<shared_ptr<bgf::Player<T>>, 2> players,
                GameKind gameKind)
        : board(move(gameBoard)), kind(gameKind) {
        engine = make_unique<bgf::GameEngine<T>>(board, move(players), nullptr);
    }

    int rows() const override { return board->get_rows(); }
    int columns() const override { return board->get_columns(); }

    string cell_text(int row, int column) const override {
        const auto matrix = board->get_display_matrix();
        const T value = matrix[row][column];

        if constexpr (is_same_v<T, char>) {
            if (value == ' ' || value == '.') return "";
            return string(1, value);
        } else {
            if (value == T{}) return "";
            return to_string(value);
        }
    }

    bool cell_enabled(int row, int column) const override {
        if (engine->get_status() != bgf::GameStatus::IN_PROGRESS ||
            engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
            return false;
        }
        return cell_has_move(row, column);
    }

    ClickResult click_cell(int row, int column, const string& extra) override {
        if (engine->get_status() != bgf::GameStatus::IN_PROGRESS ||
            engine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
            return ClickResult::Rejected;
        }

        if (kind == GAME_4X4) {
            const auto moves = legal_moves();
            if (!selectedFrom) {
                const bool validSource = any_of(
                    moves.begin(), moves.end(), [&](const auto& move) {
                        return is_origin(move, row, column);
                    });
                if (!validSource) return ClickResult::Rejected;
                selectedFrom = make_pair(row, column);
                return ClickResult::OriginSelected;
            }

            for (const auto& move : moves) {
                if (is_origin(move, selectedFrom->first, selectedFrom->second) &&
                    move.get_x() == row && move.get_y() == column) {
                    return submit(move) ? ClickResult::MoveSubmitted : ClickResult::Rejected;
                }
            }

            const bool anotherSource = any_of(
                moves.begin(), moves.end(), [&](const auto& move) {
                    return is_origin(move, row, column);
                });
            if (anotherSource) {
                selectedFrom = make_pair(row, column);
                return ClickResult::OriginSelected;
            }
            return ClickResult::Rejected;
        }

        const auto moves = legal_moves();
        if (kind == GAME_FOUR_IN_A_ROW) {
            for (const auto& move : moves) {
                if (move.get_y() == column) {
                    return submit(move) ? ClickResult::MoveSubmitted : ClickResult::Rejected;
                }
            }
            return ClickResult::Rejected;
        }

        if constexpr (is_same_v<T, int>) {
            if (kind == GAME_NUMERICAL) {
                int number = 0;
                try {
                    size_t parsed = 0;
                    number = stoi(extra, &parsed);
                    if (parsed != extra.size()) return ClickResult::Rejected;
                } catch (...) {
                    return ClickResult::Rejected;
                }

                for (const auto& move : moves) {
                    if (move.get_x() == row && move.get_y() == column &&
                        move.get_symbol() == number) {
                        return submit(move) ? ClickResult::MoveSubmitted : ClickResult::Rejected;
                    }
                }
                return ClickResult::Rejected;
            }
        } else {
            if (kind == GAME_WORD) {
                if (extra.empty()) return ClickResult::Rejected;
                const unsigned char letter = static_cast<unsigned char>(extra[0]);
                if (!isalpha(letter)) return ClickResult::Rejected;
                const char symbol = static_cast<char>(toupper(letter));
                const bool emptyCell = any_of(
                    moves.begin(), moves.end(), [&](const auto& move) {
                        return move.get_x() == row && move.get_y() == column;
                    });
                if (!emptyCell) return ClickResult::Rejected;
                return submit(bgf::Move<char>(row, column, symbol))
                    ? ClickResult::MoveSubmitted : ClickResult::Rejected;
            }
        }

        for (const auto& move : moves) {
            if (move.get_x() == row && move.get_y() == column && !move.has_origin()) {
                return submit(move) ? ClickResult::MoveSubmitted : ClickResult::Rejected;
            }
        }
        return ClickResult::Rejected;
    }

    bool game_over() const override {
        return engine->get_status() != bgf::GameStatus::IN_PROGRESS;
    }

    string status_text() const override {
        if (game_over()) return engine->get_status_message();

        const auto& player = engine->get_current_player();
        string message = "Turn: " + player.get_name();
        if constexpr (is_same_v<T, char>) {
            message += " (";
            message += player.get_symbol();
            message += ")";
            if (kind == GAME_SUS) {
                const auto* susBoard = dynamic_cast<const SUSBoard*>(board.get());
                if (susBoard) {
                    message += "    S: " + to_string(susBoard->get_score('S'));
                    message += "    U: " + to_string(susBoard->get_score('U'));
                }
            }
        } else {
            message += player.get_symbol() == 1 ? " (odd number)" : " (even number)";
        }

        if (kind == GAME_4X4 && selectedFrom) {
            message += "    Select an adjacent empty square";
        }
        return message;
    }

    optional<pair<int, int>> selected_origin() const override {
        return selectedFrom;
    }
};

constexpr int ID_GAME = 10;
constexpr int ID_MODE = 11;
constexpr int ID_NAME1 = 12;
constexpr int ID_NAME2 = 13;
constexpr int ID_EXTRA_LABEL = 14;
constexpr int ID_EXTRA = 15;
constexpr int ID_START = 16;
constexpr int ID_STATUS = 17;
constexpr int ID_FIRST_CELL = 1000;
constexpr int MAX_CELLS = 42;

HWND g_gameCombo = nullptr;
HWND g_modeCombo = nullptr;
HWND g_name1 = nullptr;
HWND g_name2 = nullptr;
HWND g_extraLabel = nullptr;
HWND g_extra = nullptr;
HWND g_status = nullptr;
HFONT g_normalFont = nullptr;
HFONT g_cellFont = nullptr;
vector<HWND> g_cells;
unique_ptr<GameSessionBase> g_session;
GameKind g_selectedKind = GAME_5X5;
bool g_gameOverShown = false;

string get_text(HWND control) {
    const int length = GetWindowTextLengthA(control);
    string text(static_cast<size_t>(length) + 1, '\0');
    if (length > 0) GetWindowTextA(control, text.data(), length + 1);
    text.resize(static_cast<size_t>(length));
    return text;
}

void set_font(HWND control, HFONT font) {
    SendMessageA(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
}

void update_extra_control() {
    if (!g_gameCombo) return;
    const int selected = static_cast<int>(SendMessageA(g_gameCombo, CB_GETCURSEL, 0, 0));
    g_selectedKind = static_cast<GameKind>(max(0, selected));

    if (g_selectedKind == GAME_WORD) {
        SetWindowTextA(g_extraLabel, "Letter (A-Z):");
        SetWindowTextA(g_extra, "");
        ShowWindow(g_extraLabel, SW_SHOW);
        ShowWindow(g_extra, SW_SHOW);
    } else if (g_selectedKind == GAME_NUMERICAL) {
        SetWindowTextA(g_extraLabel, "Number:");
        SetWindowTextA(g_extra, "");
        ShowWindow(g_extraLabel, SW_SHOW);
        ShowWindow(g_extra, SW_SHOW);
    } else {
        ShowWindow(g_extraLabel, SW_HIDE);
        ShowWindow(g_extra, SW_HIDE);
    }
}

template <typename AI>
shared_ptr<bgf::Player<char>> make_smart_ai(const string& name, char symbol) {
    return make_shared<AI>(name, symbol);
}

array<shared_ptr<bgf::Player<char>>, 2> make_char_players(
    GameKind kind, int mode, const string& firstName, const string& secondName) {
    const char firstSymbol = kind == GAME_SUS ? 'S' : 'X';
    const char secondSymbol = kind == GAME_SUS ? 'U' : 'O';

    array<shared_ptr<bgf::Player<char>>, 2> players;
    players[0] = make_shared<bgf::Player<char>>(
        firstName, firstSymbol, bgf::PlayerType::HUMAN);

    if (mode == 0) {
        players[1] = make_shared<bgf::Player<char>>(
            secondName, secondSymbol, bgf::PlayerType::HUMAN);
        return players;
    }

    if (kind == GAME_WORD) {
        players[1] = make_shared<RandomWordPlayer>(secondName);
        return players;
    }

    if (mode == 1 || kind == GAME_OBSTACLES) {
        players[1] = make_shared<bgf::RandomPlayer<char>>(secondName, secondSymbol);
        return players;
    }

    switch (kind) {
    case GAME_5X5:
        players[1] = make_smart_ai<AI5x5Player>(secondName, secondSymbol);
        break;
    case GAME_4X4:
        players[1] = make_smart_ai<FourByFourAI>(secondName, secondSymbol);
        break;
    case GAME_PYRAMID:
        players[1] = make_smart_ai<PyramidAI>(secondName, secondSymbol);
        break;
    case GAME_MEMORY_XO:
        players[1] = make_smart_ai<MemoryXOMinimaxPlayer>(secondName, secondSymbol);
        break;
    case GAME_XO:
        players[1] = make_smart_ai<XOMinimaxPlayer>(secondName, secondSymbol);
        break;
    case GAME_DIAMOND:
        players[1] = make_smart_ai<DiamondSmartAIPlayer>(secondName, secondSymbol);
        break;
    case GAME_FOUR_IN_A_ROW:
        players[1] = make_smart_ai<FourInARowAIPlayer>(secondName, secondSymbol);
        break;
    case GAME_MISERE:
        players[1] = make_smart_ai<MisereAIPlayer>(secondName, secondSymbol);
        break;
    case GAME_SUS:
        players[1] = make_smart_ai<SUSAIPlayer>(secondName, secondSymbol);
        break;
    default:
        players[1] = make_shared<bgf::RandomPlayer<char>>(secondName, secondSymbol);
        break;
    }
    return players;
}

array<shared_ptr<bgf::Player<int>>, 2> make_numerical_players(
    int mode, const string& firstName, const string& secondName) {
    array<shared_ptr<bgf::Player<int>>, 2> players;
    players[0] = make_shared<bgf::Player<int>>(
        firstName, 1, bgf::PlayerType::HUMAN);
    if (mode == 0) {
        players[1] = make_shared<bgf::Player<int>>(
            secondName, 2, bgf::PlayerType::HUMAN);
    } else {
        players[1] = make_shared<bgf::RandomPlayer<int>>(secondName, 2);
    }
    return players;
}

void destroy_cells() {
    for (HWND cell : g_cells) {
        if (IsWindow(cell)) DestroyWindow(cell);
    }
    g_cells.clear();
}

void update_screen(HWND window);

template <typename T, typename BoardType>
void install_session(shared_ptr<BoardType> gameBoard,
                     array<shared_ptr<bgf::Player<T>>, 2> players,
                     GameKind kind,
                     HWND window) {
    destroy_cells();
    shared_ptr<bgf::Board<T>> board = move(gameBoard);
    g_session = make_unique<GameSession<T>>(move(board), move(players), kind);
    const int count = g_session->rows() * g_session->columns();
    const int cellWidth = max(50, min(92, 560 / g_session->columns()));
    const int cellHeight = 58;
    const int gridWidth = cellWidth * g_session->columns();
    const int boardX = max(20, (700 - gridWidth) / 2);
    const int boardY = 170;

    for (int row = 0; row < g_session->rows(); ++row) {
        for (int column = 0; column < g_session->columns(); ++column) {
            const int id = ID_FIRST_CELL + row * g_session->columns() + column;
            HWND cell = CreateWindowA(
                "BUTTON", "", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                boardX + column * cellWidth, boardY + row * cellHeight,
                cellWidth - 3, cellHeight - 3, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                GetModuleHandleA(nullptr), nullptr);
            set_font(cell, g_cellFont);
            g_cells.push_back(cell);
        }
    }

    for (int i = count; i < MAX_CELLS; ++i) {
        const int id = ID_FIRST_CELL + i;
        HWND unused = GetDlgItem(window, id);
        if (unused) DestroyWindow(unused);
    }

    g_gameOverShown = false;
    update_screen(window);
}

void start_selected_game(HWND window) {
    update_extra_control();
    const int mode = static_cast<int>(SendMessageA(g_modeCombo, CB_GETCURSEL, 0, 0));
    string firstName = get_text(g_name1);
    string secondName = get_text(g_name2);
    if (firstName.empty()) firstName = "Player 1";
    if (secondName.empty()) secondName = mode == 0 ? "Player 2" : "Computer";

    const auto charPlayers = [&]() {
        return make_char_players(g_selectedKind, mode, firstName, secondName);
    };

    switch (g_selectedKind) {
    case GAME_5X5:
        install_session(make_shared<Board5x5>(), charPlayers(), g_selectedKind, window);
        break;
    case GAME_WORD:
        install_session(make_shared<Board3x3>(), charPlayers(), g_selectedKind, window);
        break;
    case GAME_4X4:
        install_session(make_shared<FourByFourBoard>(), charPlayers(), g_selectedKind, window);
        break;
    case GAME_PYRAMID:
        install_session(make_shared<PyramidBoard>(), charPlayers(), g_selectedKind, window);
        break;
    case GAME_OBSTACLES:
        install_session(make_shared<ObstaclesBoard>(), charPlayers(), g_selectedKind, window);
        break;
    case GAME_MEMORY_XO:
        install_session(make_shared<MemoryXOBoard>(), charPlayers(), g_selectedKind, window);
        break;
    case GAME_NUMERICAL:
        install_session(make_shared<NumericalBoard>(),
            make_numerical_players(mode, firstName, secondName),
            g_selectedKind, window);
        break;
    case GAME_XO:
        install_session(make_shared<XOBoard>(), charPlayers(), g_selectedKind, window);
        break;
    case GAME_DIAMOND:
        install_session(make_shared<DiamondBoard>(), charPlayers(), g_selectedKind, window);
        break;
    case GAME_FOUR_IN_A_ROW:
        install_session(make_shared<FourInARowBoard>(), charPlayers(), g_selectedKind, window);
        break;
    case GAME_MISERE:
        install_session(make_shared<MisereBoard>(), charPlayers(), g_selectedKind, window);
        break;
    case GAME_SUS:
        install_session(make_shared<SUSBoard>(), charPlayers(), g_selectedKind, window);
        break;
    }
}

void update_screen(HWND window) {
    if (!g_session) return;

    const int columns = g_session->columns();
    const int rows = g_session->rows();
    const auto selected = g_session->selected_origin();

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            const size_t index = static_cast<size_t>(row * columns + column);
            if (index >= g_cells.size()) continue;

            string label = g_session->cell_text(row, column);
            if (selected && selected->first == row && selected->second == column) {
                label = "[" + label + "]";
            }
            SetWindowTextA(g_cells[index], label.c_str());
            EnableWindow(g_cells[index], g_session->cell_enabled(row, column));
        }
    }

    const string status = g_session->status_text();
    SetWindowTextA(g_status, status.c_str());

    if (g_session->game_over() && !g_gameOverShown) {
        g_gameOverShown = true;
        MessageBoxA(window, status.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
    }
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_CREATE) {
        g_normalFont = CreateFontA(
            18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_cellFont = CreateFontA(
            30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        CreateWindowA("STATIC", "Game:", WS_VISIBLE | WS_CHILD,
            20, 20, 55, 25, window, nullptr, nullptr, nullptr);
        g_gameCombo = CreateWindowA("COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
            75, 18, 230, 260, window,
            reinterpret_cast<HMENU>(ID_GAME), nullptr, nullptr);
        const char* games[] = {
            "5x5 Tic-Tac-Toe", "Word Tic-Tac-Toe", "4x4 Tic-Tac-Toe",
            "Pyramid Tic-Tac-Toe", "Obstacles Tic-Tac-Toe", "Memory X-O",
            "Numerical Tic-Tac-Toe", "Classic X-O", "Diamond Tic-Tac-Toe",
            "Four In A Row", "Misere Tic-Tac-Toe", "SUS"
        };
        for (const char* game : games) {
            SendMessageA(g_gameCombo, CB_ADDSTRING, 0,
                reinterpret_cast<LPARAM>(game));
        }
        SendMessageA(g_gameCombo, CB_SETCURSEL, 0, 0);

        CreateWindowA("STATIC", "Mode:", WS_VISIBLE | WS_CHILD,
            325, 20, 55, 25, window, nullptr, nullptr, nullptr);
        g_modeCombo = CreateWindowA("COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            380, 18, 200, 100, window,
            reinterpret_cast<HMENU>(ID_MODE), nullptr, nullptr);
        SendMessageA(g_modeCombo, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>("Human vs Human"));
        SendMessageA(g_modeCombo, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>("Human vs Random"));
        SendMessageA(g_modeCombo, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>("Human vs Computer"));
        SendMessageA(g_modeCombo, CB_SETCURSEL, 2, 0);

        CreateWindowA("STATIC", "Player 1:", WS_VISIBLE | WS_CHILD,
            20, 60, 75, 25, window, nullptr, nullptr, nullptr);
        g_name1 = CreateWindowA("EDIT", "Player 1",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
            95, 58, 160, 27, window,
            reinterpret_cast<HMENU>(ID_NAME1), nullptr, nullptr);
        CreateWindowA("STATIC", "Player 2:", WS_VISIBLE | WS_CHILD,
            275, 60, 75, 25, window, nullptr, nullptr, nullptr);
        g_name2 = CreateWindowA("EDIT", "Computer",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
            350, 58, 160, 27, window,
            reinterpret_cast<HMENU>(ID_NAME2), nullptr, nullptr);

        g_extraLabel = CreateWindowA("STATIC", "",
            WS_CHILD, 20, 98, 110, 25, window,
            reinterpret_cast<HMENU>(ID_EXTRA_LABEL), nullptr, nullptr);
        g_extra = CreateWindowA("EDIT", "",
            WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
            125, 96, 80, 27, window,
            reinterpret_cast<HMENU>(ID_EXTRA), nullptr, nullptr);
        HWND startButton = CreateWindowA("BUTTON", "Start / Restart",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            530, 57, 145, 34, window,
            reinterpret_cast<HMENU>(ID_START), nullptr, nullptr);
        g_status = CreateWindowA("STATIC", "Choose a game and press Start.",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 128, 660, 30, window, reinterpret_cast<HMENU>(ID_STATUS), nullptr, nullptr);

        for (HWND control : {g_gameCombo, g_modeCombo, g_name1, g_name2,
                             g_extraLabel, g_extra, startButton, g_status}) {
            set_font(control, g_normalFont);
        }
        update_extra_control();
        start_selected_game(window);
        return 0;
    }

    if (message == WM_COMMAND) {
        const int id = LOWORD(wParam);
        const int notification = HIWORD(wParam);

        if (id == ID_GAME && notification == CBN_SELCHANGE) {
            update_extra_control();
            return 0;
        }

        if (id == ID_START) {
            start_selected_game(window);
            return 0;
        }

        if (id >= ID_FIRST_CELL && id < ID_FIRST_CELL + MAX_CELLS && g_session) {
            const int index = id - ID_FIRST_CELL;
            const int columns = g_session->columns();
            const int row = index / columns;
            const int column = index % columns;
            const ClickResult result = g_session->click_cell(
                row, column, get_text(g_extra));
            update_screen(window);
            if (result == ClickResult::Rejected) {
                SetWindowTextA(g_status, "Invalid move. Choose an available square or column.");
            }
            return 0;
        }
    }

    if (message == WM_DESTROY) {
        destroy_cells();
        if (g_normalFont) DeleteObject(g_normalFont);
        if (g_cellFont) DeleteObject(g_cellFont);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(window, message, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = "CS213BoardGamesWindow";
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);

    if (!RegisterClassA(&windowClass)) return 1;

    HWND window = CreateWindowA(
        windowClass.lpszClassName,
        "CS213 Board Games",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 720, 700,
        nullptr, nullptr, instance, nullptr);
    if (!window) return 1;

    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG message;
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    return static_cast<int>(message.wParam);
}
