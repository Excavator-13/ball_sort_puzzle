#pragma once

#include "core/Board.h"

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
int levelCount();
const LevelDefinition* findLevel(int levelIndex);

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

}  // namespace fireworks
