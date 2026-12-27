#include "Board.hpp"

#include <limits>

namespace puzzle2048 {
namespace {

struct Cell {
    int row;
    int column;
};

Cell lineCell(int line, int offset, Direction direction) {
    switch (direction) {
        case Direction::Left: return {line, offset};
        case Direction::Right: return {line, kSize - 1 - offset};
        case Direction::Up: return {offset, line};
        case Direction::Down: return {kSize - 1 - offset, line};
    }
    return {line, offset};
}

bool canMerge(int first, int second) {
    return first > 0 && first == second &&
           first <= std::numeric_limits<int>::max() / 2;
}

bool canShiftOrMerge(int first, int second) {
    return (first == 0) != (second == 0) || canMerge(first, second);
}

}  // namespace

SlideResult BoardRules::slide(Board& board, Direction direction) {
    Board next{};
    long long gained = 0;
    for (int line = 0; line < kSize; ++line) {
        std::array<int, kSize> packed{};
        int occupied = 0;
        for (int offset = 0; offset < kSize; ++offset) {
            const Cell cell = lineCell(line, offset, direction);
            const int value = board[cell.row][cell.column];
            if (value != 0) {
                packed[occupied++] = value;
            }
        }

        int output = 0;
        for (int input = 0; input < occupied; ++input) {
            int value = packed[input];
            // Consume both inputs once. A merged output cannot be read again in this move.
            if (input + 1 < occupied && canMerge(value, packed[input + 1])) {
                value *= 2;
                gained += value;
                ++input;
            }
            const Cell cell = lineCell(line, output++, direction);
            next[cell.row][cell.column] = value;
        }
    }
    const bool changed = next != board;
    board = next;
    return {changed, gained};
}

bool BoardRules::hasMove(const Board& board) {
    for (int row = 0; row < kSize; ++row) {
        for (int column = 0; column < kSize; ++column) {
            const int value = board[row][column];
            if (column + 1 < kSize && canShiftOrMerge(value, board[row][column + 1])) {
                return true;
            }
            if (row + 1 < kSize && canShiftOrMerge(value, board[row + 1][column])) {
                return true;
            }
        }
    }
    return false;
}

bool BoardRules::reaches(const Board& board, int target) {
    for (const auto& row : board) {
        for (int value : row) {
            if (value >= target) {
                return true;
            }
        }
    }
    return false;
}

}  // namespace puzzle2048
