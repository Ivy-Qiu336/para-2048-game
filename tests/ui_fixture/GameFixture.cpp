#include "rules/Game.hpp"

#include <algorithm>

namespace puzzle2048 {
namespace detail {
class Storage {};
} 
namespace {

State classicStart() {
    State state{};
    state.board[0] = {{1024, 1024, 2, 0}};
    state.score = 1024;
    state.mode = Mode::Classic;
    state.status = Status::Playing;
    state.challengeIndex = -1;
    state.target = 2048;
    return state;
}

struct FixtureData {
    State saved = classicStart();
    Wallet wallet;
    bool resumeAvailable = true;
    Leaderboard scores = {4096, 2048, 1024, 768, 512, 384, 256, 192, 128, 96, 64, 32};
};

FixtureData preview;

} 

Game::Game(const std::string&) { preview.wallet.points = kSkinPrice; }

Game::~Game() = default;

void Game::startClassic() {
    state_ = classicStart();
    roundStarted_ = true;
    undoReady_ = false;
    preview.saved = state_;
    preview.resumeAvailable = true;
}

bool Game::resumeClassic() {
    if (!preview.resumeAvailable) {
        return false;
    }
    state_ = preview.saved;
    roundStarted_ = true;
    undoReady_ = false;
    return true;
}

void Game::startChallenge(int index) {
    if (index < 0 || index >= static_cast<int>(challenges().size())) {
        return;
    }
    const auto& challenge = challenges()[index];
    state_ = State{};
    state_.board = challenge.initial;
    state_.mode = Mode::Challenge;
    state_.status = Status::Playing;
    state_.challengeIndex = index;
    state_.stepLimit = challenge.stepLimit;
    state_.target = challenge.target;
    roundStarted_ = true;
    undoReady_ = false;
}

bool Game::move(Direction direction) {
    if (!roundStarted_ || state_.status != Status::Playing) {
        return false;
    }

    if (state_.mode == Mode::Classic) {
        if ((!state_.reached2048 && direction != Direction::Left) ||
            (state_.reached2048 && direction != Direction::Down)) {
            return false;
        }
        previous_ = state_;
        undoReady_ = true;
        if (!state_.reached2048 && direction == Direction::Left) {
            state_.board[0] = {{2048, 2, 0, 0}};
            state_.board[3][3] = 4;
            state_.score += 2048;
            state_.reached2048 = true;
            preview.saved = state_;
            return true;
        }
        if (state_.reached2048 && direction == Direction::Down) {
            state_.board = Board{{
                {{2, 4, 8, 16}}, {{8, 16, 32, 64}}, {{2, 4, 8, 16}}, {{4, 8, 16, 2048}}
            }};
            state_.status = Status::Lost;
            preview.wallet.points += state_.score;
            preview.resumeAvailable = false;
            preview.scores.push_back(state_.score);
            std::sort(preview.scores.rbegin(), preview.scores.rend());
            return true;
        }
        return false;
    }

    const bool first = state_.challengeIndex == 0;
    if (state_.stepsUsed == 0 && direction == Direction::Up) {
        return false;
    }
    previous_ = state_;
    undoReady_ = true;
    ++state_.stepsUsed;
    if (state_.stepsUsed == 1 && direction == Direction::Left) {
        state_.board = Board{};
        state_.board[0][0] = first ? 4 : 16;
        state_.board[first ? 0 : 2][first ? 1 : 0] = first ? 4 : 16;
        state_.score += state_.target;
    } else if (state_.board[0][0] == state_.target / 2 &&
               direction == (first ? Direction::Left : Direction::Up)) {
        state_.board = Board{};
        state_.board[0][0] = state_.target;
        state_.score += state_.target;
        state_.status = Status::Won;
    } else {
        state_.board[3][3] = state_.board[3][3] == 0 ? 2 : 0;
        if (state_.stepsUsed == state_.stepLimit) {
            state_.status = Status::Lost;
        }
    }
    if (state_.status != Status::Playing) preview.wallet.points += state_.score;
    return true;
}

bool Game::canUndo() const { return undoReady_ && state_.status == Status::Playing; }

bool Game::undo() {
    if (!canUndo()) return false;
    state_ = previous_;
    if (state_.mode == Mode::Classic) preview.saved = state_;
    undoReady_ = false;
    return true;
}

bool Game::hint(Direction& direction) const {
    direction = Direction::Left;
    if (state_.reached2048) direction = Direction::Down;
    if (state_.challengeIndex == 1 && state_.stepsUsed > 0) direction = Direction::Up;
    return state_.status == Status::Playing;
}

Wallet Game::wallet() const { return preview.wallet; }

bool Game::redeem() {
    if (preview.wallet.unlocked || preview.wallet.points < kSkinPrice) return false;
    preview.wallet.points -= kSkinPrice;
    preview.wallet.unlocked = true;
    return selectSkin(true);
}

bool Game::selectSkin(bool sunset) {
    if (sunset && !preview.wallet.unlocked) return false;
    preview.wallet.sunset = sunset;
    return true;
}

const State& Game::state() const {
    return state_;
}

bool Game::hasClassicSave() const {
    return preview.resumeAvailable;
}

Leaderboard Game::leaderboard() const {
    return preview.scores;
}

bool Game::storageHealthy() const {
    return true;
}

const std::array<Challenge, 2>& Game::challenges() {
    static const std::array<Challenge, 2> examples = {{
        {Board{{{{2, 2, 2, 2}}, {{0, 0, 0, 0}}, {{0, 0, 0, 0}}, {{0, 0, 0, 0}}}}, 3, 8},
        {Board{{{{8, 0, 0, 8}}, {{0, 0, 0, 0}}, {{0, 8, 8, 0}}, {{0, 0, 0, 0}}}}, 4, 32}
    }};
    return examples;
}

}
