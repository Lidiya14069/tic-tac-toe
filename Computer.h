#pragma once
#include "Board.h"
#include <random>

// Компьютер играет за O, человек — за X.
class Computer {
private:
    std::mt19937 generator{std::random_device{}()};
    int randomMove(const Board& board);
    int winningMove(const Board& board, char symbol) const;
    int score(const Board& board, char player) const;
    int bestMove(const Board& board) const;

public:
    int chooseMove(const Board& board, int difficulty);
};
