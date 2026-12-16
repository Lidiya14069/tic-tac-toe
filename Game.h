#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "Board.h"
#include "Computer.h"
#include "TournamentWindow.h"


class Game {
private:
    Board board;
    Computer computer;
    TournamentWindow tournamentWindow;
    char currentPlayer = 'X';
    bool finished = false;
    HWND window = nullptr;
    HWND modeBox = nullptr;
    HWND difficultyBox = nullptr;
    HWND status = nullptr;
    HWND hint = nullptr;
    std::array<HWND, 9> buttons{};
    HFONT font = nullptr;
    HFONT cellFont = nullptr;
    HFONT titleFont = nullptr;
    HBRUSH background = nullptr;
    std::array<int, 3> winnerCells{};

    // Номера элементов окна для обработки нажатий.
    enum { Mode = 1, Difficulty = 2, Restart = 3, ShowBracket = 4, FirstCell = 100 };

    HWND addControl(const wchar_t* type, const wchar_t* text, DWORD style,
                    int x, int y, int width, int height, int id = 0);
    bool againstComputer() const;
    bool tournamentMode() const;
    void createControls();
    void showTurn();
    void newGame();
    void playMove(int position);
    void clickCell(int position);
    void drawButton(const DRAWITEMSTRUCT& item);
    static LRESULT CALLBACK windowProc(HWND handle, UINT message, WPARAM wParam, LPARAM lParam);

public:
    ~Game();
    int run(HINSTANCE instance, int showCommand);
};
