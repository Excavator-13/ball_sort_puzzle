#pragma once

#include "core/Board.h"

#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace fireworks {

struct LevelDefinition {
    int index = 0;
    std::vector<std::string> tubePatterns;
    int baseReward = 0;
    bool offersOrderChallenge = false;
    int colorCount = 0;
};

/// The three fixed levels from the design document, plus economy constants.
const std::vector<LevelDefinition>& levelDefinitions();
/// Fixed tutorial levels are 1..3. Level numbers use signed ints in saves
/// and navigation.
constexpr int kFixedLevelCount = 3;
constexpr int kMaxLevel = std::numeric_limits<int>::max();
constexpr int kLevelGeneratorVersion = 1;

int levelCount();
const LevelDefinition* findLevel(int levelIndex);

/// Difficulty helpers for the number-keyed generated levels.
int levelColorCount(int level);
int levelMixingTarget(int level);

/// Deterministically generated level data.  The route is reversed from the
/// initial board and is guaranteed to respect the real single-ball rules.
struct GeneratedLevelInfo {
    int level = 0;
    int colorCount = 0;
    int mixing = 0;
    int mixingTarget = 0;
    int referenceSteps = 0;
    int candidatesTried = 0;
    bool usedFallback = false;
    Color firstColor = Color::Red;
    Color lastColor = Color::Blue;
    std::vector<Tube> initialTubes;
    std::vector<MoveRecord> route;
    std::vector<Color> completionOrder;
};

/// Returns a cached, deterministic generated level.  A caller can lower the
/// candidate budget (0 forces the verified fallback template) to exercise the
/// fallback path without changing the normal cache.
std::optional<GeneratedLevelInfo> generatedLevelInfo(int level,
                                                     int maxCandidates = 32);

/// Stable cross-platform fingerprint of a generated level (initial board,
/// order requirement, and reference length).
std::string generatedLevelSignature(int level);

/// Parses a bottom-to-top tube string ("RRGB", "-" for empty).
std::optional<Tube> parseTubePattern(const std::string& pattern);

/// Builds the fixed puzzle for a level.  Level 3 offers both order types on
/// the exact same board layout.
std::optional<Puzzle> makePuzzle(int levelIndex, OrderType type);

/// The challenges a freshly accepted order starts with.  The preference order
/// pre-selects the independent order challenge on level 3; both toggles stay
/// editable until the first pick.
ChallengeOptions defaultChallenges(int levelIndex, OrderType type);

/// Replays a compact route such as {"BA", "CB"} through a session.  Returns
/// false if any step is not a legal move.  Used by tests and the demo docs.
bool replayRoute(SortingSession& session, const std::vector<std::string>& route);

/// Reference routes kept next to the level data so docs and tests share them.
const std::vector<std::string>& referenceRoute(int levelIndex, OrderType type);

/// Reference route as parsed indices for a generated level.
std::vector<MoveRecord> referenceMoves(int levelIndex, OrderType type);

}  // namespace fireworks
