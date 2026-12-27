#include "Game.hpp"

#include <algorithm>

namespace puzzle2048 {
namespace {

constexpr Direction directions[] = {
    Direction::Left, Direction::Up, Direction::Right, Direction::Down
};

// Challenges never spawn tiles, so a bounded search can prove a winning path.
bool findWin(const Board& board, int target, int depth, Direction& first) {
    if (depth == 0) {
        return false;
    }
    for (Direction way : directions) {
        Board copy = board;
        if (!BoardRules::slide(copy, way).changed) {
            continue;
        }
        Direction next;
        if (BoardRules::reaches(copy, target) || findWin(copy, target, depth - 1, next)) {
            first = way;
            return true;
        }
    }
    return false;
}

}  // namespace

bool Game::hint(Direction& direction) const {
    if (!roundStarted_ || state_.status != Status::Playing) {
        return false;
    }
    if (state_.mode == Mode::Challenge) {
        for (int depth = 1; depth <= state_.stepLimit - state_.stepsUsed; ++depth) {
            if (findWin(state_.board, state_.target, depth, direction)) {
                return true;
            }
        }
    }
    // Only evaluate copies. No RNG calls, score updates or extra turns.
    long long best = -1;
    for (Direction way : directions) {
        Board copy = state_.board;
        const auto result = BoardRules::slide(copy, way);
        if (!result.changed) {
            continue;
        }
        long long value = result.gained;
        for (const auto& row : copy) {
            value += 16 * std::count(row.begin(), row.end(), 0);
        }
        if (value > best) {
            best = value;
            direction = way;
        }
    }
    return best >= 0;
}

}  // namespace puzzle2048
