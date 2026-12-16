#include "Game.h"
#include <string>
#include <algorithm>

// основные цвета
namespace {
    const COLORREF pageColor = RGB(239, 244, 255);
    const COLORREF textColor = RGB(49, 57, 85);
    const COLORREF purple = RGB(113, 72, 218);
    const COLORREF coral = RGB(226, 83, 112);
    const COLORREF green = RGB(28, 126, 89);
}

// Общая функция для создания кнопок, надписей и списков.
HWND Game::addControl(const wchar_t* type, const wchar_t* text, DWORD style,
                      int x, int y, int width, int height, int id) {
    HWND control = CreateWindowW(type, text, WS_CHILD | WS_VISIBLE | style,
        x, y, width, height, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    return control;
}

bool Game::againstComputer() const {
    return SendMessageW(modeBox, CB_GETCURSEL, 0, 0) == 1;
}

bool Game::tournamentMode() const {
    return SendMessageW(modeBox, CB_GETCURSEL, 0, 0) == 2;
}

void Game::createControls() {
    font = CreateFontW(-18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    cellFont = CreateFontW(-48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    titleFont = CreateFontW(-30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

    HWND title = addControl(L"STATIC", L"Крестики-нолики", SS_CENTER, 20, 18, 400, 42);
    SendMessageW(title, WM_SETFONT, reinterpret_cast<WPARAM>(titleFont), TRUE);
    addControl(L"STATIC", L"X — фиолетовый   /   O — коралловый", SS_CENTER,
        20, 65, 400, 26);
    addControl(L"STATIC", L"Режим игры", 0, 20, 105, 220, 24);
    addControl(L"STATIC", L"Сложность", 0, 260, 105, 160, 24);
    modeBox = addControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP,
        20, 133, 225, 150, Mode);
    difficultyBox = addControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP,
        260, 133, 160, 150, Difficulty);
    SendMessageW(modeBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Человек — человек"));
    SendMessageW(modeBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Человек — компьютер"));
    SendMessageW(modeBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Турнир"));
    SendMessageW(difficultyBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Лёгкая"));
    SendMessageW(difficultyBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Средняя"));
    SendMessageW(difficultyBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Сложная"));
    SendMessageW(modeBox, CB_SETCURSEL, 0, 0);
    SendMessageW(difficultyBox, CB_SETCURSEL, 0, 0);

    status = addControl(L"STATIC", L"", SS_CENTER, 20, 182, 400, 40);
    for (int i = 0; i < 9; ++i) {
        buttons[i] = addControl(L"BUTTON", L"", WS_TABSTOP | BS_OWNERDRAW,
            58 + (i % 3) * 110, 225 + (i / 3) * 100, 104, 94, FirstCell + i);
        SendMessageW(buttons[i], WM_SETFONT, reinterpret_cast<WPARAM>(cellFont), TRUE);
    }
    addControl(L"BUTTON", L"Новая игра", WS_TABSTOP | BS_OWNERDRAW,
        100, 545, 240, 46, Restart);
    hint = addControl(L"STATIC", L"Нажмите на свободную клетку", SS_CENTER,
        20, 603, 400, 46);
    addControl(L"BUTTON", L"Участники и сетка", WS_TABSTOP | BS_OWNERDRAW,
        100, 654, 240, 40, ShowBracket);
    newGame();
}

void Game::showTurn() {
    std::wstring text = L"Ход: ";
    text += tournamentMode() ? tournamentWindow.playerName(currentPlayer)
                             : std::wstring(1, static_cast<wchar_t>(currentPlayer));
    if (tournamentMode()) {
        text += currentPlayer == 'X' ? L" (X)" : L" (O)";
    }
    SetWindowTextW(status, text.c_str());
}

void Game::newGame() {
    board = Board{};
    currentPlayer = 'X';
    finished = false;
    winnerCells = {0, 0, 0};
    for (HWND button : buttons) {
        SetWindowTextW(button, L"");
        EnableWindow(button, TRUE);
    }
    EnableWindow(difficultyBox, againstComputer());
    ShowWindow(GetDlgItem(window, ShowBracket), tournamentMode() ? SW_SHOW : SW_HIDE);
    SetWindowTextW(GetDlgItem(window, Restart), tournamentMode() ? L"Начать матч заново" : L"Новая игра");
    SetWindowTextW(hint, L"Нажмите на свободную клетку");
    if (tournamentMode()) {
        if (!tournamentWindow.active()) {
            finished = true;
            for (HWND button : buttons) EnableWindow(button, FALSE);
            std::wstring text = tournamentWindow.complete()
                ? L"Чемпион: " + tournamentWindow.champion() + L"!"
                : L"Введите участников турнира";
            SetWindowTextW(status, text.c_str());
            SetWindowTextW(GetDlgItem(window, Restart), L"Настроить турнир");
            SetWindowTextW(hint, L"Имена и турнирная сетка — в отдельном окне");
            return;
        }
        std::wstring pair = tournamentWindow.playerName('X') + L" (X) — " +
                            tournamentWindow.playerName('O') + L" (O)";
        SetWindowTextW(hint, pair.c_str());
    }
    showTurn();
}

void Game::playMove(int position) {
    if (finished || !board.makeMove(position, currentPlayer)) {
        return;
    }
    wchar_t text[] = {static_cast<wchar_t>(currentPlayer), L'\0'};
    SetWindowTextW(buttons[position - 1], text);
    EnableWindow(buttons[position - 1], FALSE);

    bool won = board.hasWinner(currentPlayer);
    finished = won || board.isFull();
    if (finished) {
        winnerCells = board.winningLine(currentPlayer);
        std::wstring name = tournamentMode() ? tournamentWindow.playerName(currentPlayer) : text;
        std::wstring result = won ? L"Победитель: " + name + L"!" : L"Ничья!";
        if (tournamentMode()) {
            SetWindowTextW(GetDlgItem(window, Restart), L"Переиграть матч");
            if (won) {
                tournamentWindow.recordWinner(currentPlayer);
                SetWindowTextW(GetDlgItem(window, Restart), L"Следующий матч");
                if (tournamentWindow.complete()) {
                    result = L"Чемпион: " + tournamentWindow.champion() + L"!";
                    SetWindowTextW(GetDlgItem(window, Restart), L"Новый турнир");
                    SetWindowTextW(hint, L"Турнир завершён. Итоговая сетка сохранена в окне.");
                } else {
                    std::wstring next = L"Далее: " + tournamentWindow.playerName('X') +
                                        L" — " + tournamentWindow.playerName('O');
                    SetWindowTextW(hint, next.c_str());
                }
            } else {
                SetWindowTextW(hint, L"Ничья не меняет сетку. Переиграйте эту пару.");
            }
        }
        SetWindowTextW(status, result.c_str());
        for (HWND button : buttons) {
            EnableWindow(button, FALSE);
        }
        return;
    }
    currentPlayer = (currentPlayer == 'X') ? 'O' : 'X';
    showTurn();
}

void Game::clickCell(int position) {
    playMove(position);
    if (!finished && againstComputer() && currentPlayer == 'O') {
        int difficulty = static_cast<int>(SendMessageW(difficultyBox, CB_GETCURSEL, 0, 0)) + 1;
        playMove(computer.chooseMove(board, difficulty));
    }
}

// Рисуем цветные кнопки стандартными средствами Windows.
void Game::drawButton(const DRAWITEMSTRUCT& item) {
    bool restart = item.CtlID == Restart || item.CtlID == ShowBracket;
    int position = static_cast<int>(item.CtlID) - FirstCell + 1;
    bool winning = std::find(winnerCells.begin(), winnerCells.end(), position) != winnerCells.end();
    wchar_t text[32]{};
    GetWindowTextW(item.hwndItem, text, 32);

    COLORREF fill = RGB(255, 255, 255);
    COLORREF ink = (text[0] == L'O') ? coral : purple;
    if (text[0] != L'\0') {
        fill = (text[0] == L'O') ? RGB(255, 237, 241) : RGB(240, 234, 255);
    }
    if (winning) {
        fill = RGB(210, 245, 225);
        ink = green;
    }
    if (restart) {
        fill = (item.itemState & ODS_SELECTED) ? RGB(91, 51, 188) : purple;
        ink = RGB(255, 255, 255);
    }

    FillRect(item.hDC, &item.rcItem, background);
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, restart ? fill : RGB(213, 220, 240));
    HGDIOBJ oldBrush = SelectObject(item.hDC, brush);
    HGDIOBJ oldPen = SelectObject(item.hDC, pen);
    RoundRect(item.hDC, item.rcItem.left, item.rcItem.top,
        item.rcItem.right, item.rcItem.bottom, 18, 18);
    SelectObject(item.hDC, oldBrush);
    SelectObject(item.hDC, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);

    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, ink);
    HGDIOBJ oldFont = SelectObject(item.hDC, restart ? font : cellFont);
    RECT bounds = item.rcItem;
    DrawTextW(item.hDC, text, -1, &bounds, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(item.hDC, oldFont);
    if (item.itemState & ODS_FOCUS) {
        InflateRect(&bounds, -6, -6);
        DrawFocusRect(item.hDC, &bounds);
    }
}


LRESULT CALLBACK Game::windowProc(HWND handle, UINT message, WPARAM wParam, LPARAM lParam) {
    Game* game = reinterpret_cast<Game*>(GetWindowLongPtrW(handle, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        auto data = reinterpret_cast<CREATESTRUCTW*>(lParam);
        game = static_cast<Game*>(data->lpCreateParams);
        game->window = handle;
        SetWindowLongPtrW(handle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(game));
    }
    if (game == nullptr) {
        return DefWindowProcW(handle, message, wParam, lParam);
    }

    switch (message) {
    case WM_CREATE:
        game->createControls();
        return 0;
    case TournamentWindow::Started:
        SendMessageW(game->modeBox, CB_SETCURSEL, 2, 0);
        game->newGame();
        SetForegroundWindow(handle);
        return 0;
    case WM_CTLCOLORSTATIC: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetBkColor(dc, pageColor);
        COLORREF ink = textColor;
        if (reinterpret_cast<HWND>(lParam) == game->status) {
            ink = game->finished ? green : (game->currentPlayer == 'X' ? purple : coral);
        }
        SetTextColor(dc, ink);
        return reinterpret_cast<LRESULT>(game->background);
    }
    case WM_DRAWITEM:
        game->drawButton(*reinterpret_cast<DRAWITEMSTRUCT*>(lParam));
        return TRUE;
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int event = HIWORD(wParam);
        if (id >= FirstCell && id < FirstCell + 9 && event == BN_CLICKED) {
            game->clickCell(id - FirstCell + 1);
        }
        if (id == ShowBracket && event == BN_CLICKED) {
            game->tournamentWindow.show(handle);
        }
        if (id == Restart && event == BN_CLICKED) {
            if (game->tournamentMode() && !game->tournamentWindow.active()) {
                game->tournamentWindow.show(handle);
            } else {
                game->newGame();
            }
        }
        if ((id == Mode || id == Difficulty) && event == CBN_SELCHANGE) {
            game->newGame();
            if (game->tournamentMode()) game->tournamentWindow.show(handle);
        }
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(handle, message, wParam, lParam);
    }
}

Game::~Game() {
    DeleteObject(font);
    DeleteObject(cellFont);
    DeleteObject(titleFont);
    DeleteObject(background);
}

int Game::run(HINSTANCE instance, int showCommand) {
    background = CreateSolidBrush(pageColor);
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = L"SimpleTicTacToe";
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.hbrBackground = background;
    if (!RegisterClassW(&windowClass)) {
        return 1;
    }

   
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT size = {0, 0, 440, 710};
    AdjustWindowRect(&size, style, FALSE);
    HWND handle = CreateWindowW(windowClass.lpszClassName, L"Крестики-нолики",
        style, CW_USEDEFAULT, CW_USEDEFAULT, size.right - size.left,
        size.bottom - size.top, nullptr, nullptr, instance, this);
    if (handle == nullptr) {
        return 1;
    }
    ShowWindow(handle, showCommand);

    MSG message{};
    int result;
    while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0) {
        HWND bracket = tournamentWindow.handle();
        if (!(bracket && IsDialogMessageW(bracket, &message)) && !IsDialogMessageW(handle, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return (result == -1) ? 1 : static_cast<int>(message.wParam);
}
