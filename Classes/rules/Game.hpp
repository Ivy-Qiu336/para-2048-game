#pragma once

#include "Board.hpp"

#include <memory>
#include <random>
#include <string>
#include <vector>

namespace puzzle2048 {

enum class Mode { Classic, Challenge };
enum class Status { Playing, Won, Lost };

constexpr int kSkinPrice = 5000;
struct Wallet {
    long long points = 0;
    bool unlocked = false;
    bool sunset = false;
};

struct State {
    Board board;
    long long score;
    Mode mode;
    Status status;
    bool reached2048;
    int challengeIndex;
    int stepsUsed;
    int stepLimit;
    int target;
};

struct Challenge {
    Board initial;
    int stepLimit;
    int target;
};

using Leaderboard = std::vector<long long>;

namespace detail { class Storage; }

class Game {
public:
    // The UTF-8 directory already exists. The UI supplies Cocos2d-x's writable directory.
    explicit Game(const std::string& dataDirectory);
    ~Game();

    void startClassic();
    bool resumeClassic();
    // Index is zero-based. An invalid index leaves the current game untouched.
    void startChallenge(int index);
    // Returns true only when the board changes. Terminal rounds ignore movement.
    bool move(Direction direction);
    bool canUndo() const;
    bool undo();
    bool hint(Direction& direction) const;
    Wallet wallet() const;
    bool redeem();
    bool selectSkin(bool sunset);
    const State& state() const;
    bool hasClassicSave() const;
    Leaderboard leaderboard() const;
    // False if loading or the latest write failed. Gameplay remains available.
    bool storageHealthy() const;
    static const std::array<Challenge, 2>& challenges();

private:
    void spawnTile();

    State state_{};
    State previous_{};
    std::mt19937 previousRandom_;
    bool undoReady_ = false;
    std::mt19937 random_;
    std::unique_ptr<detail::Storage> storage_;
    bool roundStarted_ = false;
};

}  // namespace puzzle2048
