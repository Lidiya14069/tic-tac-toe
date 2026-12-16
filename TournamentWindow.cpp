#include "TournamentWindow.h"
#include <algorithm>

namespace {
    const COLORREF page = RGB(239, 244, 255);
    const COLORREF purple = RGB(113, 72, 218);
    const COLORREF ink = RGB(49, 57, 85);
    const COLORREF green = RGB(28, 126, 89);
}

void TournamentWindow::createControls() {
    font = CreateFontW(-17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    titleFont = CreateFontW(-25, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

    auto control = [this](const wchar_t* type, const wchar_t* text, DWORD style,
                          int x, int y, int width, int height, int id) {
        HWND item = CreateWindowW(type, text, WS_CHILD | WS_VISIBLE | style,
            x, y, width, height, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr), nullptr);
        SendMessageW(item, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        return item;
    };
    control(L"STATIC", L"Количество участников", 0, 20, 64, 210, 24, 0);
    countBox = control(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP,
        20, 92, 210, 140, 10);
    for (const auto* text : {L"2 участника", L"4 участника", L"8 участников"}) {
        SendMessageW(countBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text));
    }
    SendMessageW(countBox, CB_SETCURSEL, 1, 0);
    control(L"STATIC", L"С верхней\nи нижней сеткой", 0, 20, 137, 220, 48, 0);
    for (int i = 0; i < 8; ++i) {
        std::wstring caption = L"Участник " + std::to_wstring(i + 1);
        labels[i] = control(L"STATIC", caption.c_str(), 0, 20, 196 + i * 44, 210, 20, 0);
        edits[i] = control(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL,
            20, 216 + i * 44, 210, 26, 1000 + i);
        SendMessageW(edits[i], EM_SETLIMITTEXT, 18, 0);
    }
    control(L"BUTTON", L"Начать турнир", WS_TABSTOP | BS_PUSHBUTTON,
        20, 578, 210, 38, 11);
    control(L"STATIC", L"Пары — по порядку имён.\nНичья — переигровка.", 0,
        20, 630, 220, 48, 0);
    summary = control(L"STATIC", L"Введите имена слева и нажмите «Начать турнир».", 0,
        275, 67, 1090, 48, 20);
    updateInputs();
}

void TournamentWindow::updateInputs() {
    int selection = static_cast<int>(SendMessageW(countBox, CB_GETCURSEL, 0, 0));
    int count = 2 << selection;
    for (int i = 0; i < 8; ++i) {
        ShowWindow(labels[i], i < count ? SW_SHOW : SW_HIDE);
        ShowWindow(edits[i], i < count ? SW_SHOW : SW_HIDE);
    }
}

void TournamentWindow::startTournament() {
    int selection = static_cast<int>(SendMessageW(countBox, CB_GETCURSEL, 0, 0));
    int count = 2 << selection;
    std::vector<std::wstring> names;
    for (int i = 0; i < count; ++i) {
        wchar_t text[32]{};
        GetWindowTextW(edits[i], text, 32);
        names.push_back(text);
    }
    if (!tournament.start(names)) {
        MessageBoxW(window, L"Введите разные имена для всех участников.\n"
            L"Имя должно содержать от 1 до 18 символов, кроме пробелов по краям.",
            L"Проверьте имена", MB_OK | MB_ICONINFORMATION);
        return;
    }
    refresh();
    SendMessageW(owner, Started, 0, 0);
}

void TournamentWindow::refresh() {
    std::wstring text = tournament.complete()
        ? L"Чемпион: " + tournament.champion() + L"!  Итоговые места — справа."
        : tournament.matchTitle(tournament.currentRound(), tournament.currentMatch()) +
          L": " + tournament.current().first + L" (X) — " +
          tournament.current().second + L" (O)";
    SetWindowTextW(summary, text.c_str());
    InvalidateRect(window, nullptr, TRUE);
}

void TournamentWindow::paint(HDC dc) {
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, purple);
    HGDIOBJ oldFont = SelectObject(dc, titleFont);
    TextOutW(dc, 20, 20, L"Участники", 9);
    TextOutW(dc, 275, 20, L"Турнирная сетка", 15);
    SelectObject(dc, font);

    const auto& rounds = tournament.getRounds();
    // В каждом столбце до четырёх матчей, включая матчи за остальные места.
    HPEN linePen = CreatePen(PS_SOLID, 2, RGB(193, 201, 228));
    HPEN lowerPen = CreatePen(PS_DOT, 1, RGB(226, 83, 112));
    HGDIOBJ oldPen = SelectObject(dc, linePen);
    for (int r = 0; r < static_cast<int>(rounds.size()); ++r) {
        int spacing = 126;
        int top = 145;
        int x = 275 + r * 270;
        std::wstring heading = (r + 1 == static_cast<int>(rounds.size()))
            ? L"Матчи за места" : L"Раунд " + std::to_wstring(r + 1);
        SetTextColor(dc, purple);
        TextOutW(dc, x, 117, heading.c_str(), static_cast<int>(heading.size()));

        for (int m = 0; m < static_cast<int>(rounds[r].size()); ++m) {
            int y = top + m * spacing;
            const Match& match = rounds[r][m];
            bool current = active() && r == tournament.currentRound() && m == tournament.currentMatch();
            RECT card = {x, y, x + 230, y + 96};
            HBRUSH brush = CreateSolidBrush(current ? RGB(240, 234, 255) : RGB(255, 255, 255));
            FillRect(dc, &card, brush);
            DeleteObject(brush);
            HBRUSH border = CreateSolidBrush(current ? purple : RGB(213, 220, 240));
            FrameRect(dc, &card, border);
            DeleteObject(border);

            std::wstring caption = tournament.matchTitle(r, m);
            caption += !match.winner.empty() ? L" · готово" : (current ? L" · сейчас" : L"");
            RECT captionRect = {x + 10, y + 5, x + 220, y + 27};
            SetTextColor(dc, purple);
            DrawTextW(dc, caption.c_str(), -1, &captionRect, DT_SINGLELINE | DT_END_ELLIPSIS);
            std::array<std::wstring, 2> players = {match.first, match.second};
            for (int p = 0; p < 2; ++p) {
                std::wstring name = players[p];
                if (name.empty()) {
                    name = L"Определится после раунда";
                    if (r > 0) {
                        int groupSize = static_cast<int>(rounds[0].size()) >> (r - 1);
                        int groupStart = m / groupSize * groupSize;
                        int local = m % groupSize;
                        bool lower = local >= groupSize / 2;
                        int source = groupStart + (local % (groupSize / 2)) * 2 + p + 1;
                        name = (lower ? L"Проигравший матча " : L"Победитель матча ") + std::to_wstring(source);
                    }
                }
                bool won = !match.winner.empty() && match.winner == players[p];
                RECT row = {x + 7, y + 30 + p * 29, x + 223, y + 57 + p * 29};
                if (won) {
                    HBRUSH highlight = CreateSolidBrush(RGB(210, 245, 225));
                    FillRect(dc, &row, highlight);
                    DeleteObject(highlight);
                }
                row.left += 5;
                SetTextColor(dc, won ? green : ink);
                DrawTextW(dc, name.c_str(), -1, &row, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
            }
            if (r + 1 < static_cast<int>(rounds.size())) {
                int groupSize = static_cast<int>(rounds[0].size()) >> r;
                int next = m / groupSize * groupSize + (m % groupSize) / 2;
                // Сплошная линия ведёт победителя в верхнюю ветку.
                int nextTop = 145 + next * spacing;
                MoveToEx(dc, x + 230, y + 48, nullptr);
                LineTo(dc, x + 250, y + 48);
                LineTo(dc, x + 250, nextTop + 48);
                LineTo(dc, x + 270, nextTop + 48);
                // Пунктир ведёт проигравшего в матчи за оставшиеся места.
                SelectObject(dc, lowerPen);
                int lowerTop = 145 + (next + groupSize / 2) * spacing;
                MoveToEx(dc, x + 230, y + 60, nullptr);
                LineTo(dc, x + 258, y + 60);
                LineTo(dc, x + 258, lowerTop + 48);
                LineTo(dc, x + 270, lowerTop + 48);
                SelectObject(dc, linePen);
            }
        }
    }
    SelectObject(dc, oldPen);
    DeleteObject(linePen);
    DeleteObject(lowerPen);
    if (tournament.started()) {
        SetTextColor(dc, ink);
        std::wstring legend = L"Сплошная линия — победитель; пунктир — проигравший.";
        TextOutW(dc, 275, 665, legend.c_str(), static_cast<int>(legend.size()));
    }

    // Таблица остаётся рядом с сеткой и обновляется после каждой победы.
    SetTextColor(dc, purple);
    std::wstring heading = tournament.complete() ? L"Итоговые места" : L"Текущие места";
    TextOutW(dc, 1080, 117, heading.c_str(), static_cast<int>(heading.size()));
    auto write = [dc](const std::wstring& text, int x, int y, int width) {
        RECT rect = {x, y, x + width, y + 30};
        DrawTextW(dc, text.c_str(), -1, &rect, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
    };
    SetTextColor(dc, ink);
    write(L"Место", 1080, 150, 60);
    write(L"Участник", 1145, 150, 145);
    write(L"В", 1295, 150, 25);
    write(L"Соп.", 1330, 150, 45);
    auto table = tournament.standings();
    for (int i = 0; i < static_cast<int>(table.size()); ++i) {
        int y = 188 + i * 43;
        RECT row = {1075, y, 1385, y + 38};
        HBRUSH brush = CreateSolidBrush(i == 0 ? RGB(210, 245, 225) : RGB(255, 255, 255));
        FillRect(dc, &row, brush);
        DeleteObject(brush);
        SetTextColor(dc, i == 0 ? green : ink);
        write(table[i].place, 1080, y + 3, 60);
        write(table[i].name, 1145, y + 3, 145);
        write(std::to_wstring(table[i].wins), 1295, y + 3, 25);
        write(std::to_wstring(table[i].opponentsWins), 1330, y + 3, 45);
    }
    SetTextColor(dc, ink);
    std::wstring note = L"В: победы. Соп.: сила соперников.\n";
    note += L"Место — по исходу личного матча.\nТире: матч за место ещё не сыгран.";
    RECT noteRect = {1080, 556, 1380, 680};
    DrawTextW(dc, note.c_str(), -1, &noteRect, DT_WORDBREAK);
    SelectObject(dc, oldFont);
}

LRESULT CALLBACK TournamentWindow::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    auto self = reinterpret_cast<TournamentWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        self = static_cast<TournamentWindow*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
        self->window = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    if (!self) {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    switch (message) {
    case WM_CREATE:
        self->createControls();
        return 0;
    case WM_COMMAND:
        if (LOWORD(wParam) == 10 && HIWORD(wParam) == CBN_SELCHANGE) self->updateInputs();
        if (LOWORD(wParam) == 11 && HIWORD(wParam) == BN_CLICKED) self->startTournament();
        return 0;
    case WM_CTLCOLORSTATIC:
        SetBkColor(reinterpret_cast<HDC>(wParam), page);
        SetTextColor(reinterpret_cast<HDC>(wParam), ink);
        return reinterpret_cast<LRESULT>(self->background);
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        self->paint(dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE); // Закрытие сетки не сбрасывает турнир.
        return 0;
    case WM_DESTROY:
        self->window = nullptr;
        return 0;
    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

TournamentWindow::~TournamentWindow() {
    if (IsWindow(window)) DestroyWindow(window);
    DeleteObject(font);
    DeleteObject(titleFont);
    DeleteObject(background);
}

void TournamentWindow::show(HWND parent) {
    owner = parent;
    if (!window) {
        background = CreateSolidBrush(page);
        WNDCLASSW cls{};
        cls.lpfnWndProc = windowProc;
        cls.hInstance = GetModuleHandleW(nullptr);
        cls.lpszClassName = L"TicTacToeTournament";
        cls.hbrBackground = background;
        cls.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        RegisterClassW(&cls);
        DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        RECT size = {0, 0, 1410, 700};
        AdjustWindowRect(&size, style, FALSE);
        RECT desktop{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &desktop, 0);
        int width = size.right - size.left;
        int height = size.bottom - size.top;
        int x = desktop.left + std::max(0L, (desktop.right - desktop.left - width) / 2);
        int y = desktop.top + std::max(0L, (desktop.bottom - desktop.top - height) / 2);
        window = CreateWindowW(cls.lpszClassName, L"Турнир — участники и сетка", style,
            x, y, width, height,
            nullptr, nullptr, cls.hInstance, this);
    }
    ShowWindow(window, SW_SHOW);
    SetForegroundWindow(window);
}

HWND TournamentWindow::handle() const { return window; }
bool TournamentWindow::active() const { return tournament.started() && !tournament.complete(); }
bool TournamentWindow::complete() const { return tournament.complete(); }
std::wstring TournamentWindow::playerName(char symbol) const {
    if (!active()) return L"";
    return symbol == 'X' ? tournament.current().first : tournament.current().second;
}
void TournamentWindow::recordWinner(char symbol) {
    if (active()) {
        tournament.recordWinner(playerName(symbol));
        refresh();
    }
}
std::wstring TournamentWindow::champion() const { return tournament.champion(); }
