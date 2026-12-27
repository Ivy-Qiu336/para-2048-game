#include "Storage.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <functional>
#include <locale>
#include <limits>
#include <sstream>
#include <utility>

#ifdef _WIN32
#include <codecvt>
#endif

namespace puzzle2048 {
namespace detail {
namespace {

constexpr char kFormat[] = "PUZZLE2048_V2";
constexpr char kLegacy[] = "PUZZLE2048_V1";

void credit(Wallet& wallet, long long score) {
    wallet.points += std::min(score, std::numeric_limits<long long>::max() - wallet.points);
}
constexpr char kDataName[] = "puzzle2048-v1.dat";
using File = std::unique_ptr<std::FILE, decltype(&std::fclose)>;

std::string joinPath(const std::string& directory) {
    const char last = directory.back();
    return directory + (last == '/' || last == '\\' ? "" : "/") + kDataName;
}

#ifdef _WIN32
std::wstring widePath(const std::string& path) {
    std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
    return converter.from_bytes(path);
}
#endif

File openFile(const std::string& path, bool write = false) {
#ifdef _WIN32
    return File(_wfopen(widePath(path).c_str(), write ? L"wb" : L"rb"), std::fclose);
#else
    return File(std::fopen(path.c_str(), write ? "wb" : "rb"), std::fclose);
#endif
}

bool removeIfPresent(const std::string& path) {
#ifdef _WIN32
    return _wremove(widePath(path).c_str()) == 0 || errno == ENOENT;
#else
    return std::remove(path.c_str()) == 0 || errno == ENOENT;
#endif
}

bool renameFile(const std::string& from, const std::string& to) {
#ifdef _WIN32
    return _wrename(widePath(from).c_str(), widePath(to).c_str()) == 0;
#else
    return std::rename(from.c_str(), to.c_str()) == 0;
#endif
}

bool validClassicBoard(const ClassicSave& save) {
    for (const auto& row : save.board) {
        for (int tile : row) {
            if (tile != 0 && (tile < 2 || (tile & (tile - 1)) != 0)) {
                return false;
            }
        }
    }
    return BoardRules::hasMove(save.board) &&
           save.reached2048 == BoardRules::reaches(save.board, 2048);
}

}  // namespace

Storage::Storage(const std::string& directory) {
    if (directory.empty()) {
        healthy_ = false;
        return;
    }
    path_ = joinPath(directory);
    const ReadResult primary = readFile(path_, records_);
    if (primary == ReadResult::Valid) {
        primaryValid_ = true;
        return;
    }
    const ReadResult backup = readFile(path_ + ".bak", records_);
    healthy_ = primary == ReadResult::Missing && backup != ReadResult::Invalid;
}

const ClassicSave& Storage::classicSave() const {
    return records_.classic;
}

Leaderboard Storage::leaderboard() const {
    Leaderboard sorted = records_.scores;
    std::stable_sort(sorted.begin(), sorted.end(), std::greater<long long>());
    return sorted;
}

bool Storage::healthy() const {
    return healthy_;
}

void Storage::saveClassic(const State& state, const std::mt19937& random) {
    auto& save = records_.classic;
    save.present = true;
    save.board = state.board;
    save.score = state.score;
    save.reached2048 = state.reached2048;
    save.random = random;
    healthy_ = writeFile();
}

void Storage::settleClassic(long long score) {
    credit(records_.wallet, score);
    records_.scores.push_back(score);
    records_.classic = ClassicSave{};
    healthy_ = writeFile();
}

void Storage::settleChallenge(long long score) {
    credit(records_.wallet, score);
    healthy_ = writeFile();
}

Wallet Storage::wallet() const {
    return records_.wallet;
}

bool Storage::updateWallet(const Wallet& next) {
    const Wallet before = records_.wallet;
    records_.wallet = next;
    healthy_ = writeFile();
    if (!healthy_) {
        records_.wallet = before;
    }
    return healthy_;
}

bool Storage::redeem() {
    Wallet next = wallet();
    if (next.unlocked || next.points < kSkinPrice) {
        return false;
    }
    next.points -= kSkinPrice;
    next.unlocked = true;
    next.sunset = true;
    return updateWallet(next);
}

bool Storage::selectSkin(bool sunset) {
    Wallet next = wallet();
    if (sunset && !next.unlocked) {
        return false;
    }
    next.sunset = sunset;
    return updateWallet(next);
}

Storage::ReadResult Storage::readFile(const std::string& path, Records& records) {
    const File file = openFile(path);
    if (!file) {
        return errno == ENOENT ? ReadResult::Missing : ReadResult::Invalid;
    }
    std::string contents;
    char buffer[4096];
    std::size_t count;
    while ((count = std::fread(buffer, 1, sizeof buffer, file.get())) != 0) {
        contents.append(buffer, count);
    }
    if (std::ferror(file.get())) {
        return ReadResult::Invalid;
    }
    std::istringstream input(contents);
    input.imbue(std::locale::classic());

    Records candidate;
    std::string format;
    int active = 0;
    if (!(input >> format >> active) || (format != kFormat && format != kLegacy) || (active != 0 && active != 1)) {
        return ReadResult::Invalid;
    }
    if (active == 1) {
        auto& save = candidate.classic;
        save.present = true;
        if (!(input >> save.score >> save.reached2048) || save.score < 0) {
            return ReadResult::Invalid;
        }
        for (auto& row : save.board) {
            for (int& tile : row) {
                if (!(input >> tile)) {
                    return ReadResult::Invalid;
                }
            }
        }
        if (!(input >> save.random) || !validClassicBoard(save)) {
            return ReadResult::Invalid;
        }
    }

    long long scoreCount = 0;
    if (!(input >> scoreCount) || scoreCount < 0) {
        return ReadResult::Invalid;
    }
    for (long long index = 0; index < scoreCount; ++index) {
        long long score = 0;
        if (!(input >> score) || score < 0) {
            return ReadResult::Invalid;
        }
        candidate.scores.push_back(score);
    }
    auto& wallet = candidate.wallet;
    if (format == kLegacy) {
        // V1 only stored finished classic scores. Convert once when upgrading.
        for (long long score : candidate.scores) {
            credit(wallet, score);
        }
    } else if (!(input >> wallet.points >> wallet.unlocked >> wallet.sunset) ||
               wallet.points < 0 || (wallet.sunset && !wallet.unlocked)) {
        return ReadResult::Invalid;
    }
    std::string end;
    if (!(input >> end) || end != "END" || !(input >> std::ws).eof()) {
        return ReadResult::Invalid;
    }
    records = std::move(candidate);
    return ReadResult::Valid;
}

bool Storage::writeFile() {
    if (path_.empty()) {
        return false;
    }
    std::ostringstream output;
    output.imbue(std::locale::classic());
    const auto& save = records_.classic;
    output << kFormat << '\n' << save.present << '\n';
    if (save.present) {
        output << save.score << ' ' << save.reached2048 << '\n';
        for (const auto& row : save.board) {
            for (int tile : row) {
                output << tile << ' ';
            }
            output << '\n';
        }
        output << save.random << '\n';
    }
    output << records_.scores.size() << '\n';
    for (long long score : records_.scores) {
        output << score << '\n';
    }
    const auto& wallet = records_.wallet;
    output << wallet.points << ' ' << wallet.unlocked << ' ' << wallet.sunset << '\n';
    output << "END\n";

    const std::string pending = path_ + ".tmp";
    const std::string backup = path_ + ".bak";
    File file = openFile(pending, true);
    if (!file) {
        return false;
    }
    const std::string contents = output.str();
    const auto written = std::fwrite(contents.data(), 1, contents.size(), file.get());
    const int closeStatus = std::fclose(file.release());
    if (written != contents.size() || closeStatus != 0) {
        removeIfPresent(pending);
        return false;
    }

    if (primaryValid_) {
        if (!removeIfPresent(backup) || !renameFile(path_, backup)) {
            removeIfPresent(pending);
            return false;
        }
        primaryValid_ = false;
    } else if (!removeIfPresent(path_)) {
        // A corrupt primary must not replace the recoverable backup.
        removeIfPresent(pending);
        return false;
    }
    // Keep the last committed ledger until the new snapshot and scores are in place.
    if (!renameFile(pending, path_)) {
        removeIfPresent(pending);
        return false;
    }
    primaryValid_ = true;
    removeIfPresent(backup);
    return true;
}

}  // namespace detail
}  // namespace puzzle2048
