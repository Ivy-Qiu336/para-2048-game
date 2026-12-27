// Contribution split for GitHub attribution.
// Original file: Classes/rules/Game.cpp
// B (刘茁希): constructor/destructor, startClassic, resumeClassic, startChallenge,
// wallet/redeem/selectSkin/state/hasClassicSave/leaderboard/storageHealthy/challenges.
// B's branch inside Game::move is shown as a comment excerpt below; the full function is in A's Game_A.cpp.
// The complete buildable implementation remains in the original Canvas submission.

#include "Game.hpp"
#include "Storage.hpp"

#include <algorithm>
#include <limits>

namespace puzzle2048 {
namespace {
constexpr int kClassicTarget = 2048;
}  // namespace

Game::Game(const std::string& dataDirectory)
    : random_(std::random_device{}()), storage_(new detail::Storage(dataDirectory)) {}

Game::~Game() = default;

void Game::startClassic() {
    undoReady_ = false;
    state_ = State{};
    state_.mode = Mode::Classic;
    state_.status = Status::Playing;
    state_.challengeIndex = -1;
    state_.target = kClassicTarget;
    roundStarted_ = true;
    spawnTile();
    spawnTile();
    storage_->saveClassic(state_, random_);
}

bool Game::resumeClassic() {
    const auto& save = storage_->classicSave();
    if (!save.present) {
        return false;
    }
    undoReady_ = false;
    state_ = State{};
    state_.board = save.board;
    state_.score = save.score;
    state_.mode = Mode::Classic;
    state_.status = Status::Playing;
    state_.reached2048 = save.reached2048;
    state_.challengeIndex = -1;
    state_.target = kClassicTarget;
    random_ = save.random;
    roundStarted_ = true;
    return true;
}

void Game::startChallenge(int index) {
    if (index < 0 || index >= static_cast<int>(challenges().size())) {
        return;
    }
    const auto& challenge = challenges()[index];
    undoReady_ = false;
    state_ = State{};
    state_.board = challenge.initial;
    state_.mode = Mode::Challenge;
    state_.status = Status::Playing;
    state_.challengeIndex = index;
    state_.stepLimit = challenge.stepLimit;
    state_.target = challenge.target;
    roundStarted_ = true;
}

Wallet Game::wallet() const { return storage_->wallet(); }

bool Game::redeem() { return storage_->redeem(); }

bool Game::selectSkin(bool sunset) { return storage_->selectSkin(sunset); }

const State& Game::state() const {
    return state_;
}

bool Game::hasClassicSave() const {
    return storage_->classicSave().present;
}

Leaderboard Game::leaderboard() const {
    return storage_->leaderboard();
}

bool Game::storageHealthy() const {
    return storage_->healthy();
}

const std::array<Challenge, 2>& Game::challenges() {
    static const std::array<Challenge, 2> levels{{
        {
            Board{{{{2, 2, 2, 2}}, {{0, 0, 0, 0}}, {{0, 0, 0, 0}}, {{0, 0, 0, 0}}}},
            3,
            8,
        },
        {
            Board{{{{8, 0, 0, 8}}, {{0, 0, 0, 0}}, {{0, 8, 8, 0}}, {{0, 0, 0, 0}}}},
            4,
            32,
        },
    }};
    return levels;
}

/*
B's branch inside Game::move (full function in A's Game_A.cpp):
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
*/

}  // namespace puzzle2048
