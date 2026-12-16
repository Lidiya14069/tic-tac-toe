#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <array>
#include "Tournament.h"

// Отдельное окно: ввод имён и отображение турнирной сетки.
class TournamentWindow {
private:
    Tournament tournament;
    HWND window = nullptr;
    HWND owner = nullptr;
    HWND countBox = nullptr;
    HWND summary = nullptr;
    std::array<HWND, 8> edits{};
    std::array<HWND, 8> labels{};
    HFONT font = nullptr;
    HFONT titleFont = nullptr;
    HBRUSH background = nullptr;

    void createControls();
    void updateInputs();
    void startTournament();
    void refresh();
    void paint(HDC dc);
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

public:
    // Отправляется главному окну после нажатия «Начать турнир».
    enum { Started = WM_APP + 1 };
    ~TournamentWindow();
    void show(HWND parent);
    HWND handle() const;
    bool active() const;
    bool complete() const;
    std::wstring playerName(char symbol) const;
    void recordWinner(char symbol);
    std::wstring champion() const;
};
