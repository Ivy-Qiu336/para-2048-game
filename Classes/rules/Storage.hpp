#pragma once

#include "Game.hpp"

namespace puzzle2048 {
namespace detail {

struct ClassicSave {
    bool present = false;
    Board board{};
    long long score = 0;
    bool reached2048 = false;
    std::mt19937 random;
};

class Storage {
public:
    explicit Storage(const std::string& directory);
    const ClassicSave& classicSave() const;
    Leaderboard leaderboard() const;
    bool healthy() const;
    void saveClassic(const State& state, const std::mt19937& random);
    void settleClassic(long long score);
    void settleChallenge(long long score);
    Wallet wallet() const;
    bool redeem();
    bool selectSkin(bool sunset);

private:
    struct Records {
        ClassicSave classic;
        Leaderboard scores;
        Wallet wallet;
    };

    enum class ReadResult { Missing, Invalid, Valid };

    static ReadResult readFile(const std::string& path, Records& records);
    bool writeFile();
    bool updateWallet(const Wallet& next);

    std::string path_;
    Records records_;
    bool healthy_ = true;
    bool primaryValid_ = false;
};

}  // namespace detail
}  // namespace puzzle2048
