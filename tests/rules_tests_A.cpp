// Contribution split for GitHub attribution.
// Original file: tests/rules_tests.cpp
// A (Qiu Li): testBoard, challenge hint/undo, classic hint/undo/RNG replay.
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


bool sameState(const State& left, const State& right) {
    return left.board == right.board && left.score == right.score &&
           left.mode == right.mode && left.status == right.status &&
           left.reached2048 == right.reached2048 && left.challengeIndex == right.challengeIndex &&
           left.stepsUsed == right.stepsUsed && left.stepLimit == right.stepLimit &&
           left.target == right.target;
}


void testBoard() {
    Board board{{{{2, 2, 2, 2}}, {{2, 0, 2, 4}}, {{0, 0, 0, 0}}, {{4, 4, 8, 8}}}};
    const Board adjusted{{{{4, 4, 0, 0}}, {{4, 4, 0, 0}}, {{0, 0, 0, 0}}, {{8, 16, 0, 0}}}};
    const auto left = BoardRules::slide(board, Direction::Left);
    require(left.changed && left.gained == 36 && board == adjusted,
            "Left slide must compress, consume each input once, and sum every merge.");

    board = Board{{{{2, 2, 2, 0}}, {{0, 0, 0, 0}}, {{0, 0, 0, 0}}, {{0, 0, 0, 0}}}};
    const auto right = BoardRules::slide(board, Direction::Right);
    require(right.gained == 4 && board[0] == (std::array<int, 4>{{0, 0, 2, 4}}),
            "Right slide gives priority to the pair nearest the right edge.");

    const Board vertical{{{{0, 2, 0, 0}}, {{0, 0, 0, 0}}, {{0, 2, 0, 0}}, {{0, 2, 0, 0}}}};
    board = vertical;
    const auto up = BoardRules::slide(board, Direction::Up);
    require(up.gained == 4 && board[0][1] == 4 && board[1][1] == 2 && occupied(board) == 2,
            "Up slide must scan a column from the top.");
    board = vertical;
    const auto down = BoardRules::slide(board, Direction::Down);
    require(down.gained == 4 && board[3][1] == 4 && board[2][1] == 2 && occupied(board) == 2,
            "Down slide must scan a column from the bottom.");
    const auto unchanged = BoardRules::slide(board, Direction::Down);
    require(!unchanged.changed && unchanged.gained == 0, "A blocked slide cannot earn a score.");

    board = Board{{{{2, 4, 2, 4}}, {{4, 2, 4, 2}}, {{2, 4, 2, 4}}, {{4, 2, 4, 2}}}};
    require(!BoardRules::hasMove(board), "Full alternating board must be blocked.");
    board[3][3] = 4;
    require(BoardRules::hasMove(board), "A full board with a neighbor pair can still move.");
    board[3][3] = 0;
    require(BoardRules::hasMove(board), "A tile next to an empty cell can still move.");
}

void testExtrasA(const TestLedger& files) {
    Game game(files.directory);
    game.startChallenge(0);
    const State first = game.state();
    Direction hint;
    require(game.hint(hint) && hint == Direction::Left &&
            sameState(first, game.state()),
            "Challenge hint must find a winning move without advancing.");
    require(game.move(hint) && game.undo() &&
            sameState(first, game.state()) && !game.undo(),
            "Undo must restore challenge score and steps exactly once.");

    game.startClassic();
    const State before = game.state();
    require(game.hint(hint) && sameState(before, game.state()) && game.move(hint),
            "Classic hint should be legal and side-effect free.");
    const State after = game.state();
    require(game.undo() && sameState(before, game.state()), "Classic undo failed.");

    Game replay(files.directory);
    require(replay.resumeClassic() && sameState(before, replay.state()) &&
            replay.move(hint) && sameState(after, replay.state()),
            "RNG undo did not persist.");

    Game terminal(files.directory);
    terminal.startChallenge(0);
    require(terminal.move(Direction::Left) && terminal.move(Direction::Left),
            "Challenge terminal setup failed.");
    require(!terminal.undo(), "Terminal challenge must not be undoable.");
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: rules_tests_A <existing dedicated test directory>\n";
        return 2;
    }
    try {
        const TestLedger files(argv[1]);
        testBoard();
        testExtrasA(files);
        std::cout << "PASS: A board, undo, hint, RNG replay\n";
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
