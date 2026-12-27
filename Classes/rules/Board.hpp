#pragma once

#include <array>

namespace puzzle2048 {

constexpr int kSize = 4;
using Board = std::array<std::array<int, kSize>, kSize>;

enum class Direction { Left, Right, Up, Down };

struct SlideResult {
    bool changed;
    long long gained;
};

class BoardRules {
public:
    static SlideResult slide(Board& board, Direction direction);
    static bool hasMove(const Board& board);
    static bool reaches(const Board& board, int target);
};

}  // namespace puzzle2048
