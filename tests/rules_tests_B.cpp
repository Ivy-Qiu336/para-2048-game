// Contribution split for GitHub attribution.
// Original file: tests/rules_tests.cpp
// B (Liu Zhuoxi): challenges, classic/resume, milestone/ranking, recovery, V1 migration/redemption/isolation.
// The complete buildable implementation remains in the original Canvas submission.

#include "rules/Game.hpp"
#include "rules/Storage.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

using namespace puzzle2048;

void require(bool passed, const char* description) {
    if (!passed) {
        throw std::runtime_error(description);
    }
}

class TestLedger {
public:
    explicit TestLedger(const std::string& directory)
        : directory(directory), data(directory + "/puzzle2048-v1.dat") {
        for (const std::string& path : {data, data + ".bak", data + ".tmp"}) {
            require(!std::ifstream(path).good(), "Use a dedicated directory with no existing save.");
        }
    }

    ~TestLedger() {
        std::remove((data + ".tmp").c_str());
        std::remove((data + ".bak").c_str());
        std::remove(data.c_str());
    }

    std::string directory;
    std::string data;
};

int occupied(const Board& board) {
    int count = 0;
    for (const auto& row : board) {
        count += static_cast<int>(std::count_if(row.begin(), row.end(),
                                                [](int tile) { return tile != 0; }));
    }
    return count;
}

int sum(const Board& board) {
    int total = 0;
    for (const auto& row : board) {
        for (int tile : row) {
            total += tile;
        }
    }
    return total;
}

bool sameState(const State& left, const State& right) {
    return left.board == right.board && left.score == right.score &&
           left.mode == right.mode && left.status == right.status &&
           left.reached2048 == right.reached2048 && left.challengeIndex == right.challengeIndex &&
           left.stepsUsed == right.stepsUsed && left.stepLimit == right.stepLimit &&
           left.target == right.target;
}

void seedClassic(const std::string& directory, const Board& board, long long score,
                 std::mt19937::result_type seed = 83) {
    detail::Storage store(directory);
    State saved{};
    saved.board = board;
    saved.score = score;
    saved.reached2048 = BoardRules::reaches(board, 2048);
    store.saveClassic(saved, std::mt19937(seed));
    require(store.healthy(), "Test fixture could not write classic save.");
}

void testChallenges(const std::string& directory) {
    Game game(directory);
    game.startChallenge(0);
    require(!game.move(Direction::Up) && game.state().stepsUsed == 0,
            "An ineffective challenge input cannot consume a step.");
    require(game.move(Direction::Left) && game.state().score == 8 &&
            game.state().board[0] == (std::array<int, 4>{{4, 4, 0, 0}}) &&
            game.state().stepsUsed == 1 && sum(game.state().board) == 8,
            "Challenge 1 must reproduce the course example without spawning.");
    require(game.move(Direction::Left) && game.state().status == Status::Won &&
            game.state().score == 16 && game.state().stepsUsed == 2,
            "Two left moves beat challenge 1.");
    require(!game.move(Direction::Down), "A won challenge cannot change.");

    game.startChallenge(0);
    require(game.move(Direction::Left) && game.move(Direction::Down) && game.move(Direction::Up) &&
            game.state().status == Status::Lost && game.state().stepsUsed == 3,
            "Challenge 1 must fail after three effective moves without reaching 8.");
    game.startChallenge(0);
    require(game.move(Direction::Left) && game.move(Direction::Down) && game.move(Direction::Left) &&
            game.state().status == Status::Won && game.state().stepsUsed == 3,
            "Reaching the target on the last allowed step must be a win.");

    game.startChallenge(1);
    require(game.move(Direction::Left) && game.move(Direction::Up), "Challenge 2 replay failed.");
    const State expected = game.state();
    require(expected.status == Status::Won && expected.stepsUsed == 2 && expected.score == 64 &&
            expected.board[0][0] == 32 && occupied(expected.board) == 1,
            "Challenge 2 must combine both rows into a single 32.");
    game.startChallenge(1);
    game.move(Direction::Left);
    game.move(Direction::Up);
    require(sameState(game.state(), expected), "The same challenge inputs must replay exactly.");
    game.startChallenge(2);
    require(sameState(game.state(), expected), "An invalid challenge index must be ignored.");
    require(game.leaderboard().empty() && !game.hasClassicSave(),
            "Challenge results cannot modify classic records.");
}

void testClassicAndResume(const std::string& directory) {
    {
        Game game(directory);
        require(!game.hasClassicSave() && !game.move(Direction::Left), "Expected no current game.");
        game.startClassic();
        require(game.state().score == 0 && occupied(game.state().board) == 2,
                "Classic must start with exactly two tiles and score zero.");
        for (const auto& row : game.state().board) {
            for (int tile : row) {
                require(tile == 0 || tile == 2 || tile == 4, "Illegal opening tile value.");
            }
        }
        require(game.hasClassicSave() && game.storageHealthy(), "Opening must auto-save.");
    }
    const Board board{{{{2, 4, 0, 0}}, {{0, 0, 0, 0}}, {{0, 0, 0, 0}}, {{0, 0, 0, 0}}}};
    seedClassic(directory, board, 19);
    State after;
    {
        Game game(directory);
        require(game.resumeClassic() && game.state().board == board && game.state().score == 19,
                "A fresh Game must restore the entire saved board and score.");
        require(!game.move(Direction::Left) && game.state().board == board && game.state().score == 19,
                "Classic no-op cannot add a tile or change the score.");
        require(game.move(Direction::Right) && occupied(game.state().board) == 3 &&
                (sum(game.state().board) == 8 || sum(game.state().board) == 10),
                "Moving classic without a merge must add exactly one 2 or 4.");
        after = game.state();
        game.startChallenge(0);
        require(game.resumeClassic() && sameState(game.state(), after),
                "Entering a challenge must leave the classic save intact.");
    }
    seedClassic(directory, board, 19);
    Game repeated(directory);
    require(repeated.resumeClassic() && repeated.move(Direction::Right) &&
            sameState(repeated.state(), after),
            "Resuming the same engine state must reproduce the spawn after an ineffective input.");
    repeated.startClassic();
    require(repeated.leaderboard().empty(), "Replacing an unfinished game cannot rank its score.");
}

void testMilestoneAndRanking(const std::string& directory) {
    const Board nearMilestone{{{{1024, 1024, 0, 0}}, {{0, 0, 0, 0}}, {{0, 0, 0, 0}}, {{0, 0, 0, 0}}}};
    seedClassic(directory, nearMilestone, 0);
    {
        Game game(directory);
        require(game.resumeClassic() && game.move(Direction::Left) &&
                game.state().reached2048 && game.state().score == 2048 &&
                game.state().status == Status::Playing && game.leaderboard().empty(),
                "Making 2048 must set the milestone and allow continued play without ranking.");
    }
    {
        Game resumed(directory);
        require(resumed.resumeClassic() && resumed.state().reached2048 &&
                resumed.state().status == Status::Playing && resumed.move(Direction::Right),
                "The milestone and ability to play must survive restarting the app.");
    }

    const Board nearEnd{{{{8, 0, 4, 16}}, {{16, 2, 8, 32}}, {{8, 16, 2, 8}}, {{16, 8, 16, 2}}}};
    for (long long score : {73LL, 101LL}) {
        seedClassic(directory, nearEnd, score);
        Game game(directory);
        require(game.resumeClassic() && game.move(Direction::Left) &&
                game.state().status == Status::Lost && game.state().score == score &&
                !game.hasClassicSave() && game.storageHealthy(),
                "A final blocked board must move the game into ranked history.");
        require(!game.move(Direction::Right), "More input after settlement must have no effect.");
    }
    Game reopened(directory);
    require(!reopened.resumeClassic() && reopened.leaderboard() == (Leaderboard{101, 73}),
            "Sorted history must survive restart with exactly one record per finished game.");
}

void testRecovery(const TestLedger& files) {
    Game game(files.directory);
    game.startClassic();
    const State snapshot = game.state();
    const std::string backup = files.data + ".bak";
    require(std::rename(files.data.c_str(), backup.c_str()) == 0, "Could not arrange backup test.");
    Game interrupted(files.directory);
    require(interrupted.storageHealthy() && interrupted.resumeClassic() &&
            sameState(interrupted.state(), snapshot),
            "The previous snapshot must recover when promotion of a new save was interrupted.");

    {
        std::ofstream bad(files.data, std::ios::binary);
        bad << "BROKEN";
        require(bad.good(), "Could not arrange damaged primary for test.");
    }
    Game corrupt(files.directory);
    require(!corrupt.storageHealthy() && corrupt.resumeClassic() && sameState(corrupt.state(), snapshot),
            "A corrupt primary must produce a warning and allow a valid backup to be resumed.");
    corrupt.startClassic();
    Game repaired(files.directory);
    require(corrupt.storageHealthy() && repaired.storageHealthy() && repaired.resumeClassic() &&
            sameState(repaired.state(), corrupt.state()) && repaired.leaderboard() == (Leaderboard{101, 73}),
            "A subsequent save must repair the primary and preserve past scores.");
}

void testExtrasB(const TestLedger& files) {
    {
        std::ofstream legacy(files.data);
        legacy << "PUZZLE2048_V1\n0\n2\n4000\n984\nEND\n";
    }
    Game game(files.directory);
    require(game.wallet().points == 4984 && !game.redeem() && !game.selectSkin(true),
            "Legacy credit or insufficient balance check failed.");

    game.startChallenge(0);
    require(game.move(Direction::Left) && game.move(Direction::Left) &&
            game.wallet().points == 5000,
            "Challenge terminal credit must happen once.");
    require(game.redeem() && !game.redeem() && game.wallet().points == 0 &&
            game.wallet().sunset && game.wallet().unlocked,
            "Redemption must cost 5000 once.");

    Game reopened(files.directory);
    require(reopened.wallet().sunset && reopened.selectSkin(false),
            "Skin not persisted.");
    Game switched(files.directory);
    require(switched.wallet().unlocked && !switched.wallet().sunset &&
            switched.selectSkin(true),
            "Unlocked skin should be freely switchable.");

    switched.startClassic();
    Game replay(files.directory);
    replay.startChallenge(0);
    replay.move(Direction::Left);
    replay.move(Direction::Down);
    replay.move(Direction::Up);
    require(replay.wallet().points == 8 && replay.hasClassicSave() &&
            replay.leaderboard() == (Leaderboard{4000, 984}),
            "Challenge loss credit/isolation failed.");
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: rules_tests_B <existing dedicated test directory>\n";
        return 2;
    }
    try {
        const TestLedger files(argv[1]);
        testChallenges(files.directory);
        testClassicAndResume(files.directory);
        testMilestoneAndRanking(files.directory);
        testRecovery(files);
        testExtrasB(files);
        std::cout << "PASS: B challenges, classic, ranking, recovery, migration, redemption\n";
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
