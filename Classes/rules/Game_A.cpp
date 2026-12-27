// Contribution split for GitHub attribution.
// Original file: Classes/rules/Game.cpp
// A (邱栎): Game::move, Game::canUndo, Game::undo, Game::spawnTile.
// The complete buildable implementation remains in the original Canvas submission.

#include "Game.hpp"
#include "Storage.hpp"

#include <algorithm>
#include <limits>

namespace puzzle2048 {
namespace {
constexpr int kClassicTarget = 2048;
}  // namespace

bool Game::move(Direction direction) {
    if (!roundStarted_ || state_.status != Status::Playing) {
        return false;
    }
    const State before = state_;
    const SlideResult result = BoardRules::slide(state_.board, direction);
    if (!result.changed) {
        return false;
    }

    previous_ = before;
    previousRandom_ = random_;
    undoReady_ = true;
    const long long remaining = std::numeric_limits<long long>::max() - state_.score;
    state_.score += std::min(remaining, result.gained);
    if (state_.mode == Mode::Challenge) {
        ++state_.stepsUsed;
        if (BoardRules::reaches(state_.board, state_.target)) {
            state_.status = Status::Won;
        } else if (state_.stepsUsed == state_.stepLimit) {
            state_.status = Status::Lost;
        }
        if (state_.status != Status::Playing) {
            storage_->settleChallenge(state_.score);
        }
        return true;
    }

    spawnTile();
    state_.reached2048 = state_.reached2048 || BoardRules::reaches(state_.board, kClassicTarget);
    if (BoardRules::hasMove(state_.board)) {
        storage_->saveClassic(state_, random_);
    } else {
        state_.status = Status::Lost;
        storage_->settleClassic(state_.score);
    }
    return true;
}

bool Game::canUndo() const {
    // A settled score has already been credited. Never reopen it through Undo.
    return undoReady_ && state_.status == Status::Playing;
}

bool Game::undo() {
    if (!canUndo()) {
        return false;
    }
    state_ = previous_;
    random_ = previousRandom_;
    undoReady_ = false;
    if (state_.mode == Mode::Classic) {
        storage_->saveClassic(state_, random_);
    }
    return true;
}

void Game::spawnTile() {
    std::array<int, kSize * kSize> emptyCells{};
    int count = 0;
    for (int row = 0; row < kSize; ++row) {
        for (int column = 0; column < kSize; ++column) {
            if (state_.board[row][column] == 0) {
                emptyCells[count++] = row * kSize + column;
            }
        }
    }
    if (count == 0) {
        return;
    }
    std::uniform_int_distribution<int> position(0, count - 1);
    std::uniform_int_distribution<int> valueRoll(1, 10);
    const int cell = emptyCells[position(random_)];
    state_.board[cell / kSize][cell % kSize] = (valueRoll(random_) == 1) ? 4 : 2;
}

}  // namespace puzzle2048
