#include "core/Levels.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <map>
#include <mutex>
#include <numeric>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace fireworks {
namespace {

using State = std::vector<Tube>;

constexpr int kDefaultCandidateLimit = 32;
constexpr int kMaxReverseSteps = 2000;
constexpr int kMaxTemplateSteps = 12000;
constexpr int kDuplicateWindow = 8;
constexpr std::size_t kGeneratedCacheLimit = 256;

struct Rng {
    explicit Rng(std::uint64_t seed) : state_(seed) {}

    std::uint64_t next() {
        state_ += 0x9E3779B97F4A7C15ULL;
        std::uint64_t z = state_;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

    int below(int count) {
        if (count <= 1) {
            return 0;
        }
        return static_cast<int>(next() % static_cast<std::uint64_t>(count));
    }

    std::uint64_t state_ = 0;
};

std::uint64_t hashValues(std::initializer_list<std::uint64_t> values) {
    std::uint64_t hash = 1469598103934665603ULL;
    for (std::uint64_t value : values) {
        for (int byte = 0; byte < 8; ++byte) {
            hash ^= (value >> (byte * 8)) & 0xFFULL;
            hash *= 1099511628211ULL;
        }
    }
    return hash;
}

struct StageInfo {
    int colorCount = 4;
    int position = 1;
    int length = 7;
};

StageInfo stageForLevel(int level) {
    StageInfo stage;
    if (level <= 10) {
        stage = StageInfo{4, level - 4 + 1, 7};
    } else if (level <= 20) {
        stage = StageInfo{5, level - 11 + 1, 10};
    } else if (level <= 30) {
        stage = StageInfo{6, level - 21 + 1, 10};
    } else if (level <= 40) {
        stage = StageInfo{7, level - 31 + 1, 10};
    } else {
        const int block = (level - 41) / 5;
        static const std::array<int, 5> cycle{6, 7, 7, 8, 8};
        stage.colorCount = cycle[static_cast<std::size_t>(block % 5)];
        stage.position = (level - 41) % 5 + 1;
        stage.length = 5;
    }
    return stage;
}

int firstLevelMixing(int colorCount) {
    switch (colorCount) {
        case 4:
            return 5;
        case 5:
            return 6;
        case 6:
            return 7;
        case 7:
            return 9;
        case 8:
            return 10;
        default:
            return colorCount;
    }
}

int targetMixingForStage(const StageInfo& stage) {
    if (stage.position <= 1) {
        return firstLevelMixing(stage.colorCount);
    }
    const int low = firstLevelMixing(stage.colorCount);
    const int lowNext = low + 1;
    const int high = 2 * stage.colorCount;
    if (high <= lowNext) {
        return lowNext;
    }
    const int t = stage.position - 1;
    const int denominator = std::max(1, stage.length - 2);
    return lowNext + (high - lowNext) * (t - 1) / denominator;
}

std::pair<int, int> mixingBoundsForLevel(int level) {
    const StageInfo stage = stageForLevel(level);
    const int low = firstLevelMixing(stage.colorCount);
    if (stage.position <= 1) {
        return {std::max(0, low - 1), low + 1};
    }
    // Every following level of a stage must be more mixed than its first
    // level.  The target still steers the search, but an occasional high-mix
    // candidate is preferable to falling back just because a random walk
    // landed on the other side of the target band.
    return {low + 1, 3 * stage.colorCount};
}

int countMixing(const State& tubes) {
    int mixing = 0;
    for (const Tube& tube : tubes) {
        for (std::size_t index = 1; index < tube.size(); ++index) {
            if (tube[index] != tube[index - 1]) {
                ++mixing;
            }
        }
    }
    return mixing;
}

bool isTargetShape(const State& tubes, int colorCount, int* mixing) {
    if (static_cast<int>(tubes.size()) != colorCount + 2) {
        return false;
    }
    int empty = 0;
    for (const Tube& tube : tubes) {
        if (tube.empty()) {
            ++empty;
            continue;
        }
        if (static_cast<int>(tube.size()) != kTubeCapacity) {
            return false;
        }
        bool mixed = false;
        for (std::size_t index = 1; index < tube.size(); ++index) {
            if (tube[index] != tube[index - 1]) {
                mixed = true;
                break;
            }
        }
        if (!mixed) {
            return false;
        }
    }
    if (empty != 2) {
        return false;
    }
    std::array<int, kPlayableColorCount> counts{};
    for (const Tube& tube : tubes) {
        for (Color color : tube) {
            const int index = static_cast<int>(color);
            if (index < 0 || index >= colorCount) {
                return false;
            }
            ++counts[static_cast<std::size_t>(index)];
        }
    }
    for (int index = 0; index < colorCount; ++index) {
        if (counts[static_cast<std::size_t>(index)] != kTubeCapacity) {
            return false;
        }
    }
    if (mixing != nullptr) {
        *mixing = countMixing(tubes);
    }
    return true;
}

struct ReverseMove {
    int from = -1;
    int to = -1;
};

std::vector<ReverseMove> reverseMoves(const State& tubes) {
    std::vector<ReverseMove> moves;
    const int count = static_cast<int>(tubes.size());
    for (int from = 0; from < count; ++from) {
        const Tube& source = tubes[static_cast<std::size_t>(from)];
        if (source.empty()) {
            continue;
        }
        const Color top = source.back();
        if (source.size() >= 2 &&
            source[source.size() - 2] != top) {
            // Removing the top ball must leave the source empty or expose the
            // same colour, which is the forward leg's legal target check.
            continue;
        }
        for (int to = 0; to < count; ++to) {
            if (to == from) {
                continue;
            }
            const Tube& destination = tubes[static_cast<std::size_t>(to)];
            if (static_cast<int>(destination.size()) >= kTubeCapacity) {
                continue;
            }
            if (destination.size() == kTubeCapacity - 1 &&
                destination[0] == top && destination[1] == top &&
                destination[2] == top) {
                // A forward source can never have been a locked product.
                continue;
            }
            moves.push_back(ReverseMove{from, to});
        }
    }
    return moves;
}

std::vector<ReverseMove> removeReverseCycles(
    const std::vector<State>& history,
    const std::vector<ReverseMove>& moves) {
    std::vector<ReverseMove> kept;
    std::map<State, int> seen;
    seen[history.front()] = 0;
    int keptIndex = 0;
    for (std::size_t index = 0; index < moves.size(); ++index) {
        const State& next = history[index + 1];
        const auto found = seen.find(next);
        if (found != seen.end()) {
            const int target = found->second;
            kept.resize(static_cast<std::size_t>(target));
            keptIndex = target;
            for (auto it = seen.begin(); it != seen.end();) {
                if (it->second > target) {
                    it = seen.erase(it);
                } else {
                    ++it;
                }
            }
            continue;
        }
        kept.push_back(moves[index]);
        ++keptIndex;
        seen[next] = keptIndex;
    }
    return kept;
}

std::optional<GeneratedLevelInfo> verifyCandidate(
    int level, int colorCount, const State& tubes,
    const std::vector<MoveRecord>& forwardMoves, int mixing, int mixingTarget,
    int candidatesTried, bool usedFallback) {
    int actualMixing = 0;
    if (!isTargetShape(tubes, colorCount, &actualMixing)) {
        return std::nullopt;
    }

    Puzzle puzzle;
    puzzle.level = level;
    puzzle.type = OrderType::Normal;
    puzzle.initialTubes = tubes;
    puzzle.baseReward = 30;
    puzzle.challengeTip = kChallengeTip;
    puzzle.colorCount = colorCount;
    puzzle.offersOrderChallenge = true;
    puzzle.referenceSteps = static_cast<int>(forwardMoves.size());

    SortingSession plain(puzzle);
    if (!plain.replayMoves(forwardMoves) || !plain.isSolved()) {
        return std::nullopt;
    }
    const std::vector<Color>& order = plain.completionOrder();
    if (static_cast<int>(order.size()) != colorCount || order.empty() ||
        order.front() == order.back()) {
        return std::nullopt;
    }

    Puzzle ordered = puzzle;
    ordered.orderFirstColor = order.front();
    ordered.orderLastColor = order.back();
    ordered.type = OrderType::Preference;
    SortingSession check(ordered, ChallengeOptions{false, true});
    if (!check.replayMoves(forwardMoves) || !check.isSolved() ||
        check.orderChallengeStatus() != OrderChallengeStatus::Met) {
        return std::nullopt;
    }

    GeneratedLevelInfo info;
    info.level = level;
    info.colorCount = colorCount;
    info.mixing = actualMixing;
    info.mixingTarget = mixingTarget;
    info.referenceSteps = static_cast<int>(forwardMoves.size());
    info.candidatesTried = candidatesTried;
    info.usedFallback = usedFallback;
    info.firstColor = order.front();
    info.lastColor = order.back();
    info.initialTubes = tubes;
    info.route = forwardMoves;
    info.completionOrder = order;
    // Keep the caller's expected mixing when it supplied one for diagnostics;
    // the actual value always comes from the board.
    (void)mixing;
    return info;
}

std::optional<GeneratedLevelInfo> candidateFromHistory(
    int level, int colorCount, const State& targetTubes,
    const std::vector<ReverseMove>& reversePath, int mixing, int mixingTarget,
    int candidatesTried, bool usedFallback) {
    std::vector<MoveRecord> forward;
    forward.reserve(reversePath.size());
    for (auto it = reversePath.rbegin(); it != reversePath.rend(); ++it) {
        forward.push_back(MoveRecord{it->to, it->from});
    }
    return verifyCandidate(level, colorCount, targetTubes, forward, mixing,
                           mixingTarget, candidatesTried, usedFallback);
}

std::string localTubeSignature(const Tube& tube) {
    std::array<int, kPlayableColorCount> labels;
    labels.fill(0);
    std::string result;
    result.reserve(tube.size());
    int nextLabel = 1;
    for (Color color : tube) {
        const int index = static_cast<int>(color);
        if (index < 0 || index >= kPlayableColorCount) {
            result.push_back('?');
            continue;
        }
        if (labels[static_cast<std::size_t>(index)] == 0) {
            labels[static_cast<std::size_t>(index)] = nextLabel++;
        }
        result.push_back(static_cast<char>('0' + labels[static_cast<std::size_t>(index)]));
    }
    return result;
}

std::string localBoardSignature(const State& tubes) {
    std::vector<std::string> patterns;
    patterns.reserve(tubes.size());
    for (const Tube& tube : tubes) {
        patterns.push_back(localTubeSignature(tube));
    }
    std::sort(patterns.begin(), patterns.end());
    std::string signature;
    for (const std::string& pattern : patterns) {
        signature += pattern;
        signature.push_back('/');
    }
    return signature;
}

bool equivalentUpToColorAndTube(const State& first, const State& second,
                                int colorCount) {
    if (first.size() != second.size()) {
        return false;
    }
    if (localBoardSignature(first) != localBoardSignature(second)) {
        return false;
    }

    std::vector<Tube> mappedSecond = second;
    std::sort(mappedSecond.begin(), mappedSecond.end());
    std::vector<int> permutation(static_cast<std::size_t>(colorCount));
    std::iota(permutation.begin(), permutation.end(), 0);
    do {
        std::vector<Tube> mappedFirst;
        mappedFirst.reserve(first.size());
        for (const Tube& tube : first) {
            Tube mapped;
            mapped.reserve(tube.size());
            for (Color color : tube) {
                const int index = static_cast<int>(color);
                if (index < 0 || index >= colorCount) {
                    mapped.clear();
                    break;
                }
                mapped.push_back(
                    static_cast<Color>(permutation[static_cast<std::size_t>(index)]));
            }
            mappedFirst.push_back(std::move(mapped));
        }
        std::sort(mappedFirst.begin(), mappedFirst.end());
        if (mappedFirst == mappedSecond) {
            return true;
        }
    } while (std::next_permutation(permutation.begin(), permutation.end()));
    return false;
}

std::mutex& generatorMutex() {
    static std::mutex mutex;
    return mutex;
}

std::map<int, GeneratedLevelInfo>& generatedCache() {
    static std::map<int, GeneratedLevelInfo> cache;
    return cache;
}

bool isDuplicateOfRecent(int level, const State& tubes, int colorCount) {
    const std::map<int, GeneratedLevelInfo>& cache = generatedCache();
    const int firstRecent = std::max(4, level - kDuplicateWindow);
    for (int previous = level - 1; previous >= firstRecent; --previous) {
        const auto found = cache.find(previous);
        if (found == cache.end() ||
            found->second.colorCount != colorCount) {
            continue;
        }
        if (equivalentUpToColorAndTube(tubes, found->second.initialTubes,
                                       colorCount)) {
            return true;
        }
    }
    return false;
}

std::optional<GeneratedLevelInfo> generateFallbackTemplate(int colorCount,
                                                           int targetMixing,
                                                           int templateIndex) {
    // Templates are fixed per colour count and target mixing, then transformed
    // by colour and tube permutations for each level.  This keeps the fallback
    // reproducible even when a caller deliberately exhausts candidates.
    auto& templates =
        []() -> std::map<std::tuple<int, int, int>, GeneratedLevelInfo>& {
        static std::map<std::tuple<int, int, int>, GeneratedLevelInfo> value;
        return value;
    }();
    const auto key = std::make_tuple(colorCount, targetMixing, templateIndex);
    const auto cached = templates.find(key);
    if (cached != templates.end()) {
        return cached->second;
    }

    std::optional<GeneratedLevelInfo> best;
    int bestDifference = 1000000;
    for (int walk = 0; walk < 64; ++walk) {
        const std::uint64_t seed =
            templateIndex == 0
                ? hashValues({0x54454D504C415445ULL,
                              static_cast<std::uint64_t>(kLevelGeneratorVersion),
                              static_cast<std::uint64_t>(colorCount),
                              static_cast<std::uint64_t>(targetMixing),
                              static_cast<std::uint64_t>(walk)})
                : hashValues({0x54454D504C415446ULL,
                              static_cast<std::uint64_t>(kLevelGeneratorVersion),
                              static_cast<std::uint64_t>(colorCount),
                              static_cast<std::uint64_t>(targetMixing),
                              static_cast<std::uint64_t>(templateIndex),
                              static_cast<std::uint64_t>(walk)});
        Rng rng(seed);
        State tubes(static_cast<std::size_t>(colorCount + 2));
        for (int color = 0; color < colorCount; ++color) {
            tubes[static_cast<std::size_t>(color)] =
                Tube(kTubeCapacity, static_cast<Color>(color));
        }
        std::vector<State> history{tubes};
        std::vector<ReverseMove> moves;
        for (int step = 0; step < kMaxTemplateSteps; ++step) {
            const std::vector<ReverseMove> legal = reverseMoves(tubes);
            if (legal.empty()) {
                break;
            }
            const ReverseMove move = legal[static_cast<std::size_t>(
                rng.below(static_cast<int>(legal.size())))];
            const Color ball = tubes[static_cast<std::size_t>(move.from)].back();
            tubes[static_cast<std::size_t>(move.from)].pop_back();
            tubes[static_cast<std::size_t>(move.to)].push_back(ball);
            history.push_back(tubes);
            moves.push_back(move);

            int mixing = 0;
            if (!isTargetShape(tubes, colorCount, &mixing)) {
                continue;
            }
            const int difference = std::abs(mixing - targetMixing);
            if (difference >= bestDifference) {
                continue;
            }
            const std::vector<ReverseMove> trimmed =
                removeReverseCycles(history, moves);
            const std::optional<GeneratedLevelInfo> candidate =
                candidateFromHistory(0, colorCount, tubes, trimmed, mixing,
                                     targetMixing, 0, true);
            if (candidate) {
                best = candidate;
                bestDifference = difference;
                if (bestDifference == 0) {
                    templates[key] = *best;
                    return *best;
                }
            }
        }
        if (best && walk >= 7) {
            break;
        }
    }
    if (best) {
        templates[key] = *best;
        return *best;
    }
    return std::nullopt;
}

std::optional<GeneratedLevelInfo> transformFallbackTemplate(
    const GeneratedLevelInfo& base, int level, int colorCount,
    int targetMixing, int variant, int candidatesTried) {
    Rng rng(hashValues({0x46414C4C4241434BULL,
                        static_cast<std::uint64_t>(kLevelGeneratorVersion),
                        static_cast<std::uint64_t>(level),
                        static_cast<std::uint64_t>(colorCount),
                        static_cast<std::uint64_t>(targetMixing),
                        static_cast<std::uint64_t>(variant)}));
    std::vector<int> colorPermutation(static_cast<std::size_t>(colorCount));
    std::iota(colorPermutation.begin(), colorPermutation.end(), 0);
    for (int index = colorCount - 1; index > 0; --index) {
        const int other = rng.below(index + 1);
        std::swap(colorPermutation[static_cast<std::size_t>(index)],
                  colorPermutation[static_cast<std::size_t>(other)]);
    }
    std::vector<int> tubePermutation(static_cast<std::size_t>(colorCount + 2));
    std::iota(tubePermutation.begin(), tubePermutation.end(), 0);
    for (int index = colorCount + 1; index > 0; --index) {
        const int other = rng.below(index + 1);
        std::swap(tubePermutation[static_cast<std::size_t>(index)],
                  tubePermutation[static_cast<std::size_t>(other)]);
    }

    State tubes(static_cast<std::size_t>(colorCount + 2));
    for (int oldTube = 0; oldTube < colorCount + 2; ++oldTube) {
        Tube mapped;
        for (Color color : base.initialTubes[static_cast<std::size_t>(oldTube)]) {
            const int oldColor = static_cast<int>(color);
            mapped.push_back(static_cast<Color>(
                colorPermutation[static_cast<std::size_t>(oldColor)]));
        }
        tubes[static_cast<std::size_t>(tubePermutation[static_cast<std::size_t>(oldTube)])] =
            std::move(mapped);
    }
    std::vector<MoveRecord> route;
    route.reserve(base.route.size());
    for (const MoveRecord& move : base.route) {
        route.push_back(MoveRecord{
            tubePermutation[static_cast<std::size_t>(move.from)],
            tubePermutation[static_cast<std::size_t>(move.to)]});
    }
    int mixing = 0;
    isTargetShape(tubes, colorCount, &mixing);
    return verifyCandidate(level, colorCount, tubes, route, mixing,
                           targetMixing, candidatesTried, true);
}

std::optional<GeneratedLevelInfo> generateFallbackLevel(int level,
                                                        int colorCount,
                                                        int targetMixing,
                                                        int candidatesTried) {
    std::optional<GeneratedLevelInfo> lastValid;
    for (int templateIndex = 0; templateIndex < 32; ++templateIndex) {
        const std::optional<GeneratedLevelInfo> base =
            generateFallbackTemplate(colorCount, targetMixing, templateIndex);
        if (!base) {
            continue;
        }
        if (isDuplicateOfRecent(level, base->initialTubes, colorCount)) {
            continue;
        }
        const std::optional<GeneratedLevelInfo> transformed =
            transformFallbackTemplate(*base, level, colorCount, targetMixing,
                                      templateIndex, candidatesTried);
        if (!transformed) {
            continue;
        }
        lastValid = transformed;
        if (!isDuplicateOfRecent(level, transformed->initialTubes, colorCount)) {
            return transformed;
        }
    }
    return lastValid;
}

std::optional<GeneratedLevelInfo> generateLevelUncached(int level,
                                                        int maxCandidates) {
    const StageInfo stage = stageForLevel(level);
    const int colorCount = stage.colorCount;
    const int target = targetMixingForStage(stage);
    const auto [lower, upper] = mixingBoundsForLevel(level);

    int candidatesTried = 0;
    const int budget = std::max(0, maxCandidates);
    int walks = 0;
    while (candidatesTried < budget && walks < budget) {
        ++walks;
        Rng rng(hashValues({0x47454E4552415445ULL,
                            static_cast<std::uint64_t>(kLevelGeneratorVersion),
                            static_cast<std::uint64_t>(level),
                            static_cast<std::uint64_t>(walks)}));
        State tubes(static_cast<std::size_t>(colorCount + 2));
        for (int color = 0; color < colorCount; ++color) {
            tubes[static_cast<std::size_t>(color)] =
                Tube(kTubeCapacity, static_cast<Color>(color));
        }
        std::vector<State> history{tubes};
        std::vector<ReverseMove> path;

        for (int step = 0; step < kMaxReverseSteps; ++step) {
            const std::vector<ReverseMove> legal = reverseMoves(tubes);
            if (legal.empty()) {
                break;
            }
            const ReverseMove move = legal[static_cast<std::size_t>(
                rng.below(static_cast<int>(legal.size())))];
            const Color ball = tubes[static_cast<std::size_t>(move.from)].back();
            tubes[static_cast<std::size_t>(move.from)].pop_back();
            tubes[static_cast<std::size_t>(move.to)].push_back(ball);
            history.push_back(tubes);
            path.push_back(move);

            int mixing = 0;
            if (!isTargetShape(tubes, colorCount, &mixing)) {
                continue;
            }
            ++candidatesTried;
            if (mixing < lower || mixing > upper ||
                isDuplicateOfRecent(level, tubes, colorCount)) {
                break;  // next candidate comes from a fresh deterministic walk
            }
            const std::vector<ReverseMove> trimmed =
                removeReverseCycles(history, path);
            const std::optional<GeneratedLevelInfo> candidate =
                candidateFromHistory(level, colorCount, tubes, trimmed, mixing,
                                     target, candidatesTried, false);
            if (candidate) {
                return candidate;
            }
            break;
        }
    }

    return generateFallbackLevel(level, colorCount, target, candidatesTried);
}

void generateRecentDependencies(int level) {
    const int colorCount = stageForLevel(level).colorCount;
    int first = level;
    // Each repeating tier has a gap longer than the duplicate window.
    // The early seven-color tiers can join across a shorter gap, so find
    // the first dependency by following same-color orders across windows.
    for (int previous = level - 1;
         previous >= std::max(4, first - kDuplicateWindow); --previous) {
        if (stageForLevel(previous).colorCount == colorCount) {
            first = previous;
        }
    }

    auto& cache = generatedCache();
    for (int current = first; current < level; ++current) {
        if (stageForLevel(current).colorCount != colorCount ||
            cache.find(current) != cache.end()) {
            continue;
        }
        std::optional<GeneratedLevelInfo> info =
            generateLevelUncached(current, kDefaultCandidateLimit);
        if (info) {
            cache.emplace(current, std::move(*info));
        }
    }
}

}  // namespace

int levelColorCount(int level) {
    if (level < 1) {
        return 0;
    }
    if (level == 1) {
        return 2;
    }
    if (level == 2) {
        return 3;
    }
    if (level == 3) {
        return 4;
    }
    return stageForLevel(level).colorCount;
}

int levelMixingTarget(int level) {
    if (level < 4) {
        return 0;
    }
    return targetMixingForStage(stageForLevel(level));
}

std::optional<GeneratedLevelInfo> generatedLevelInfo(int level,
                                                     int maxCandidates) {
    if (level < 4) {
        return std::nullopt;
    }
    std::lock_guard<std::mutex> lock(generatorMutex());
    auto& cache = generatedCache();
    if (maxCandidates == kDefaultCandidateLimit) {
        const auto found = cache.find(level);
        if (found != cache.end()) {
            return found->second;
        }
    }
    if (cache.size() >= kGeneratedCacheLimit) {
        cache.clear();
    }
    generateRecentDependencies(level);
    std::optional<GeneratedLevelInfo> info =
        generateLevelUncached(level, maxCandidates);
    if (info && maxCandidates == kDefaultCandidateLimit) {
        cache.emplace(level, *info);
    }
    return info;
}

std::string generatedLevelSignature(int level) {
    const std::optional<GeneratedLevelInfo> info = generatedLevelInfo(level);
    if (!info) {
        return std::string();
    }
    std::uint64_t hash = 1469598103934665603ULL;
    const auto feed = [&hash](int value) {
        hash ^= static_cast<std::uint64_t>(static_cast<unsigned char>(value + 1));
        hash *= 1099511628211ULL;
    };
    feed(static_cast<int>(info->colorCount));
    for (const Tube& tube : info->initialTubes) {
        feed(-2);
        for (Color color : tube) {
            feed(static_cast<int>(color));
        }
        feed(-3);
    }
    feed(static_cast<int>(info->firstColor));
    feed(static_cast<int>(info->lastColor));
    feed(info->referenceSteps);
    std::ostringstream stream;
    stream << std::hex << std::setfill('0') << std::setw(16) << hash;
    return stream.str();
}

}  // namespace fireworks
