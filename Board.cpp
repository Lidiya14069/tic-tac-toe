#include "Board.h"

bool Board::makeMove(int position, char symbol) {
    if (position < 1 || position > 9) {
        return false;
    }
    int index = position - 1;
    if (cells[index] == 'X' || cells[index] == 'O') {
        return false;
    }
    cells[index] = symbol;
    ++moves;
    return true;
}

bool Board::hasWinner(char symbol) const {
    return winningLine(symbol)[0] != 0;
}

std::array<int, 3> Board::winningLine(char symbol) const {
    // Три строки, три столбца и две диагонали.
    const int lines[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
        {0, 4, 8}, {2, 4, 6}
    };
    for (const auto& line : lines) {
        if (cells[line[0]] == symbol &&
            cells[line[1]] == symbol &&
            cells[line[2]] == symbol) {
            return {line[0] + 1, line[1] + 1, line[2] + 1};
        }
    }
    return {0, 0, 0};
}

bool Board::isFull() const {
    return moves == 9;
}

std::vector<int> Board::freeCells() const {
    std::vector<int> positions;
    for (int i = 0; i < 9; ++i) {
        if (cells[i] != 'X' && cells[i] != 'O') {
            positions.push_back(i + 1);
        }
    }
    return positions;
}
