#include "Computer.h"
#include <algorithm>

int Computer::randomMove(const Board& board) {
    auto positions = board.freeCells();
    std::uniform_int_distribution<int> distribution(0, static_cast<int>(positions.size()) - 1);
    return positions[distribution(generator)];
}

int Computer::winningMove(const Board& board, char symbol) const {
    for (int position : board.freeCells()) {
        Board copy = board;
        copy.makeMove(position, symbol);
        if (copy.hasWinner(symbol)) {
            return position;
        }
    }
    return 0;
}


int Computer::score(const Board& board, char player) const {
    char opponent = (player == 'X') ? 'O' : 'X';
    if (board.hasWinner(opponent)) {
        return -1;
    }
    if (board.isFull()) {
        return 0;
    }
    int best = -2;
    for (int position : board.freeCells()) {
        Board copy = board;
        copy.makeMove(position, player);
        best = std::max(best, -score(copy, opponent));
    }
    return best;
}

int Computer::bestMove(const Board& board) const {
    int best = -2;
    int chosen = 0;
    for (int position : board.freeCells()) {
        Board copy = board;
        copy.makeMove(position, 'O');
        int value = -score(copy, 'X');
        if (value > best) {
            best = value;
            chosen = position;
        }
    }
    return chosen;
}

int Computer::chooseMove(const Board& board, int difficulty) {
    if (difficulty == 3) {
        return bestMove(board);
    }
    if (difficulty == 2) {
        int position = winningMove(board, 'O');
        if (position == 0) {
            position = winningMove(board, 'X');
        }
        if (position != 0) {
            return position;
        }
    }
    return randomMove(board);
}
