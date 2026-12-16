#pragma once
#include <array>
#include <vector>

// Хранит поле и проверяет результат хода.
class Board {
private:
    std::array<char, 9> cells = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    int moves = 0;

public:
    bool makeMove(int position, char symbol);
    bool hasWinner(char symbol) const;
    std::array<int, 3> winningLine(char symbol) const;
    bool isFull() const;
    std::vector<int> freeCells() const;
};
