#include "core/Levels.h"

#include <cctype>
#include <map>

namespace fireworks {
namespace {

std::vector<LevelDefinition> buildLevels() {
    return {
        LevelDefinition{1, {"RRR", "BBBR", "B"}, 30, false, 2},
        LevelDefinition{2, {"RRGB", "BBRR", "GGGB", "-"}, 30, false, 3},
        LevelDefinition{3, {"RRGB", "GRBR", "YGBY", "YYGB", "-", "-"}, 30, true, 4},
    };
}

}  // namespace

const std::vector<LevelDefinition>& levelDefinitions() {
    static const std::vector<LevelDefinition> levels = buildLevels();
    return levels;
}

int levelCount() { return kMaxLevel; }

const LevelDefinition* findLevel(int levelIndex) {
    for (const LevelDefinition& level : levelDefinitions()) {
        if (level.index == levelIndex) {
            return &level;
        }
    }
    return nullptr;
}

std::optional<Tube> parseTubePattern(const std::string& pattern) {
    Tube tube;
    for (char raw : pattern) {
        if (raw == '-' || raw == ' ' || raw == '_') {
            continue;
        }
        const char code = static_cast<char>(std::toupper(static_cast<unsigned char>(raw)));
        const std::optional<Color> color = colorFromCode(code);
        if (!color) {
            return std::nullopt;
        }
        tube.push_back(*color);
    }
    if (static_cast<int>(tube.size()) > kTubeCapacity) {
        return std::nullopt;
    }
    return tube;
}

std::optional<Puzzle> makePuzzle(int levelIndex, OrderType type) {
    if (levelIndex > kFixedLevelCount) {
        const std::optional<GeneratedLevelInfo> generated =
            generatedLevelInfo(levelIndex);
        if (!generated) {
            return std::nullopt;
        }
        Puzzle puzzle;
        puzzle.level = levelIndex;
        puzzle.type = type;
        puzzle.baseReward = 30;
        puzzle.challengeTip = kChallengeTip;
        puzzle.colorCount = generated->colorCount;
        puzzle.offersOrderChallenge = true;
        puzzle.orderFirstColor = generated->firstColor;
        puzzle.orderLastColor = generated->lastColor;
        puzzle.referenceSteps = generated->referenceSteps;
        puzzle.initialTubes = generated->initialTubes;
        return puzzle;
    }

    const LevelDefinition* level = findLevel(levelIndex);
    if (level == nullptr) {
        return std::nullopt;
    }
    if (type == OrderType::Preference && !level->offersOrderChallenge) {
        return std::nullopt;
    }

    Puzzle puzzle;
    puzzle.level = level->index;
    puzzle.type = type;
    puzzle.baseReward = level->baseReward;
    puzzle.challengeTip = kChallengeTip;
    puzzle.colorCount = level->colorCount;
    puzzle.offersOrderChallenge = level->offersOrderChallenge;

    for (const std::string& pattern : level->tubePatterns) {
        std::optional<Tube> tube = parseTubePattern(pattern);
        if (!tube) {
            return std::nullopt;
        }
        puzzle.initialTubes.push_back(std::move(*tube));
    }
    puzzle.referenceSteps =
        static_cast<int>(referenceRoute(levelIndex, type).size());
    return puzzle;
}

ChallengeOptions defaultChallenges(int levelIndex, OrderType type) {
    ChallengeOptions options;
    const LevelDefinition* level = findLevel(levelIndex);
    options.ordered =
        level != nullptr && level->offersOrderChallenge &&
        type == OrderType::Preference;
    return options;
}

bool replayRoute(SortingSession& session, const std::vector<std::string>& route) {
    for (const std::string& move : route) {
        if (move.size() != 2) {
            return false;
        }
        const int from = std::toupper(static_cast<unsigned char>(move[0])) - 'A';
        const int to = std::toupper(static_cast<unsigned char>(move[1])) - 'A';
        if (from < 0 || to < 0) {
            return false;
        }
        if (session.selected() != from) {
            const MoveResult selected = session.clickTube(from);
            if (selected.kind != MoveResult::Kind::Selected) {
                return false;
            }
        }
        const MoveResult moved = session.clickTube(to);
        if (moved.kind != MoveResult::Kind::Moved) {
            return false;
        }
    }
    return true;
}

const std::vector<std::string>& referenceRoute(int levelIndex, OrderType type) {
    static const std::vector<std::string> empty;
    static const std::vector<std::string> level1 = {"BA", "CB"};
    static const std::vector<std::string> level2 = {"AD", "CD", "AC", "BA", "BA", "BD", "BD"};
    static const std::vector<std::string> level3Ordered = {
        "AE", "AF", "BA", "BE", "BA", "BF", "DB", "DF",
        "CD", "CE", "CF", "CD", "BE"};
    static const std::vector<std::string> level3Normal = {
        "AE", "AF", "BA", "BE", "BA", "BF", "DE", "DF",
        "CD", "CE", "CF", "CD"};
    static std::map<int, std::vector<std::string>> generatedRoutes;

    if (levelIndex == 1) {
        return level1;
    }
    if (levelIndex == 2) {
        return level2;
    }
    if (levelIndex == 3) {
        return type == OrderType::Preference ? level3Ordered : level3Normal;
    }
    if (levelIndex > kFixedLevelCount) {
        const auto cached = generatedRoutes.find(levelIndex);
        if (cached != generatedRoutes.end()) {
            return cached->second;
        }
        const std::optional<GeneratedLevelInfo> generated =
            generatedLevelInfo(levelIndex);
        if (!generated) {
            return empty;
        }
        std::vector<std::string> route;
        route.reserve(generated->route.size());
        for (const MoveRecord& move : generated->route) {
            std::string step;
            step.push_back(static_cast<char>('A' + move.from));
            step.push_back(static_cast<char>('A' + move.to));
            route.push_back(std::move(step));
        }
        const auto inserted =
            generatedRoutes.emplace(levelIndex, std::move(route));
        return inserted.first->second;
    }
    return empty;
}

std::vector<MoveRecord> referenceMoves(int levelIndex, OrderType type) {
    std::vector<MoveRecord> moves;
    if (levelIndex > kFixedLevelCount) {
        const std::optional<GeneratedLevelInfo> generated =
            generatedLevelInfo(levelIndex);
        if (generated) {
            return generated->route;
        }
        return moves;
    }
    for (const std::string& step : referenceRoute(levelIndex, type)) {
        if (step.size() != 2) {
            continue;
        }
        const int from = std::toupper(static_cast<unsigned char>(step[0])) - 'A';
        const int to = std::toupper(static_cast<unsigned char>(step[1])) - 'A';
        moves.push_back(MoveRecord{from, to});
    }
    return moves;
}

}  // namespace fireworks
