#include "core/Board.h"
#include "core/Challenge.h"
#include "core/Levels.h"
#include "core/Progress.h"

#include <QtTest>

#include <algorithm>
#include <map>
#include <numeric>
#include <set>

using namespace fireworks;

namespace {

/// Deterministic monotonic clock used by every challenge test.
class FakeClock {
public:
    ChallengeClock::NowFn function() {
        return [this]() { return nowMs; };
    }
    void advance(long long ms) { nowMs += ms; }
    long long nowMs = 0;
};

Puzzle makeBoardPuzzle(std::vector<std::string> patterns,
                       OrderType type = OrderType::Normal, int baseReward = 30,
                       int tip = 10) {
    Puzzle puzzle;
    puzzle.type = type;
    puzzle.baseReward = baseReward;
    puzzle.challengeTip = tip;
    puzzle.offersOrderChallenge = (type == OrderType::Preference);
    std::set<Color> colors;
    for (const std::string& pattern : patterns) {
        const std::optional<Tube> tube = parseTubePattern(pattern);
        Q_ASSERT(tube.has_value());
        for (Color color : *tube) {
            colors.insert(color);
        }
        puzzle.initialTubes.push_back(*tube);
    }
    puzzle.colorCount = static_cast<int>(colors.size());
    return puzzle;
}

bool clickMove(SortingSession& session, int from, int to) {
    if (session.selected() != from) {
        const MoveResult selected = session.clickTube(from);
        if (selected.kind != MoveResult::Kind::Selected) {
            return false;
        }
    }
    return session.clickTube(to).moved();
}

void expectColors(const std::vector<Color>& actual,
                  const std::vector<Color>& expected) {
    QVERIFY2(actual.size() == expected.size(), "completion order size mismatch");
    for (std::size_t i = 0; i < expected.size(); ++i) {
        QVERIFY2(actual[i] == expected[i],
                 qPrintable(QStringLiteral("completion order differs at %1").arg(i)));
    }
}

Puzzle puzzleFromGenerated(const GeneratedLevelInfo& info) {
    Puzzle puzzle;
    puzzle.level = info.level;
    puzzle.type = OrderType::Normal;
    puzzle.initialTubes = info.initialTubes;
    puzzle.baseReward = 30;
    puzzle.challengeTip = kChallengeTip;
    puzzle.colorCount = info.colorCount;
    puzzle.offersOrderChallenge = true;
    puzzle.orderFirstColor = info.firstColor;
    puzzle.orderLastColor = info.lastColor;
    puzzle.referenceSteps = info.referenceSteps;
    return puzzle;
}

std::string localTubeSignature(const Tube& tube) {
    std::map<Color, int> labels;
    std::string result;
    int next = 1;
    for (Color color : tube) {
        auto found = labels.find(color);
        if (found == labels.end()) {
            found = labels.emplace(color, next++).first;
        }
        result.push_back(static_cast<char>('0' + found->second));
    }
    return result;
}

std::string localBoardSignature(const std::vector<Tube>& tubes) {
    std::vector<std::string> patterns;
    for (const Tube& tube : tubes) {
        patterns.push_back(localTubeSignature(tube));
    }
    std::sort(patterns.begin(), patterns.end());
    std::string result;
    for (const std::string& pattern : patterns) {
        result += pattern;
        result.push_back('/');
    }
    return result;
}

bool isColorAndTubePermutation(const std::vector<Tube>& first,
                               const std::vector<Tube>& second,
                               int colorCount) {
    if (first.size() != second.size() ||
        localBoardSignature(first) != localBoardSignature(second)) {
        return false;
    }
    std::vector<Tube> sortedSecond = second;
    std::sort(sortedSecond.begin(), sortedSecond.end());
    std::vector<int> permutation(static_cast<std::size_t>(colorCount));
    std::iota(permutation.begin(), permutation.end(), 0);
    do {
        std::vector<Tube> mapped;
        mapped.reserve(first.size());
        for (const Tube& tube : first) {
            Tube converted;
            for (Color color : tube) {
                converted.push_back(static_cast<Color>(
                    permutation[static_cast<std::size_t>(static_cast<int>(color))]));
            }
            mapped.push_back(converted);
        }
        std::sort(mapped.begin(), mapped.end());
        if (mapped == sortedSecond) {
            return true;
        }
    } while (std::next_permutation(permutation.begin(), permutation.end()));
    return false;
}

int stageStartFor(int level) {
    if (level <= 10) {
        return 4;
    }
    if (level <= 20) {
        return 11;
    }
    if (level <= 30) {
        return 21;
    }
    if (level <= 40) {
        return 31;
    }
    return 41 + ((level - 41) / 5) * 5;
}

}  // namespace

class CoreRulesTest : public QObject {
    Q_OBJECT

private slots:
    void selectingAndDeselecting();
    void emptyTubeIsLegalTarget();
    void sameColorTargetMovesOneBall();
    void invalidTargetsKeepSelection();
    void legalTargetsAreListed();
    void completedTubeLocksAndTracksOrder();
    void undoRestoresBoardAndCompletion();
    void undoWithEmptyHistoryDoesNothing();
    void restartRestoresInitialAndKeepsOrderType();
    void referenceLevelOne();
    void referenceLevelTwo();
    void referenceLevelThreePreference();
    void referenceLevelThreeNormalConflicts();
    void orderStatusRecoversAfterUndo();
    void deliveryRequiresSolvedAndPaysOnce();
    void levelThreeOrdersShareTheSameBoard();
    void levelCatalogIsValid();
    void challengeDefaultsAndAvailability();
    void firstPickLocksChallengesAndStartsClock();
    void timedChallengeCanPauseAndResume();
    void completionStopsClockAndUndoResumes();
    void restartResetsClockAndUnlocksChallenges();
    void timedOutStillDeliversBaseReward();
    void fourChallengeCombinationsPaySeparately();
    void perTubeShapesArePrunedByUndo();
    void perTubeTextPhrasesSurviveSnapshotAndUndo();
    void runSnapshotRoundTrip();
    void malformedRunIsRejected();
    void challengeTimeLimits();
    void progressDefaultsAndPurchases();
    void shopCatalogHasSixItemsAndScenes();
    void equipmentCanBeUnequippedAndReequipped();
    void customTextValidation();
    void customTextCollectionsChargePerPhrase();
    void allItemsCanBePurchasedEquippedAndRemoved();
    void deliveryUnlocksLevelsAndCaps();
    void eightColorRoundTrip();
    void generatedOrderUsesDynamicEnds();
    void generatedLevelsSolveNormallyAndOrdered();
    void generatedFallbackAndSignatureSamples();
    void generatedDifficultyStatsAndTimeLimits();
    void deliveryContinuesBeyondFixedLevels();
};

void CoreRulesTest::selectingAndDeselecting() {
    SortingSession session(makeBoardPuzzle({"RRB", "BB", "B", "-"}));
    QCOMPARE(session.selected(), -1);

    const MoveResult selected = session.clickTube(0);
    QCOMPARE(selected.kind, MoveResult::Kind::Selected);
    QCOMPARE(session.selected(), 0);

    const MoveResult deselected = session.clickTube(0);
    QCOMPARE(deselected.kind, MoveResult::Kind::Deselected);
    QCOMPARE(session.selected(), -1);

    QCOMPARE(session.clickTube(3).kind, MoveResult::Kind::Ignored);
    QVERIFY(!session.canSelect(3));
    QCOMPARE(session.moveCount(), 0);
}

void CoreRulesTest::emptyTubeIsLegalTarget() {
    SortingSession session(makeBoardPuzzle({"RRB", "BB", "B", "-"}));
    QVERIFY(session.isLegalTarget(0, 3));
    QVERIFY(clickMove(session, 0, 3));
    QCOMPARE(static_cast<int>(session.tubes()[0].size()), 2);
    QCOMPARE(static_cast<int>(session.tubes()[3].size()), 1);
    QCOMPARE(session.tubes()[3].back(), Color::Blue);
    QCOMPARE(session.moveCount(), 1);
}

void CoreRulesTest::sameColorTargetMovesOneBall() {
    SortingSession session(makeBoardPuzzle({"RRB", "BB", "B", "-"}));
    QVERIFY(session.isLegalTarget(0, 2));
    QVERIFY(clickMove(session, 0, 2));
    QCOMPARE(static_cast<int>(session.tubes()[0].size()), 2);
    QCOMPARE(static_cast<int>(session.tubes()[2].size()), 2);
    QCOMPARE(session.tubes()[2].back(), Color::Blue);
}

void CoreRulesTest::invalidTargetsKeepSelection() {
    // D is full but mixed, so it is neither a source target nor a valid target.
    SortingSession session(makeBoardPuzzle({"RRB", "GGGG", "GGG", "RGBY"}));
    QVERIFY(!session.isTubeComplete(3));

    QCOMPARE(session.clickTube(0).kind, MoveResult::Kind::Selected);
    // Different top colour.
    QCOMPARE(session.clickTube(2).kind, MoveResult::Kind::Ignored);
    QCOMPARE(session.selected(), 0);
    // Full tube.
    QCOMPARE(session.clickTube(3).kind, MoveResult::Kind::Ignored);
    QCOMPARE(session.selected(), 0);
    QCOMPARE(session.moveCount(), 0);
    QCOMPARE(static_cast<int>(session.tubes()[0].size()), 3);
    QCOMPARE(static_cast<int>(session.tubes()[3].size()), 4);
}

void CoreRulesTest::legalTargetsAreListed() {
    SortingSession session(makeBoardPuzzle({"RRB", "BB", "B", "-"}));
    // A top is blue: both other blue tubes have room and D is empty.
    QVERIFY(session.legalTargetsFrom(0) == (std::vector<int>{1, 2, 3}));
}

void CoreRulesTest::completedTubeLocksAndTracksOrder() {
    const std::optional<Puzzle> puzzle = makePuzzle(1, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle);

    QVERIFY(clickMove(session, 1, 0));  // BA: red completes
    QVERIFY(session.isTubeComplete(0));
    QVERIFY(!session.canSelect(0));
    QCOMPARE(static_cast<int>(session.completionOrder().size()), 1);
    QCOMPARE(session.completionOrder().front(), Color::Red);
    QVERIFY(!session.isLegalTarget(1, 0));

    // A completed tube cannot be used as a normal source either.
    QCOMPARE(session.clickTube(0).kind, MoveResult::Kind::Ignored);
    QCOMPARE(session.selected(), -1);

    // C -> B completes blue without touching the locked red tube.
    QVERIFY(clickMove(session, 2, 1));
    QVERIFY(session.isTubeComplete(1));
    expectColors(session.completionOrder(), {Color::Red, Color::Blue});
    QVERIFY(session.isSolved());
}

void CoreRulesTest::undoRestoresBoardAndCompletion() {
    const std::optional<Puzzle> puzzle = makePuzzle(1, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle);

    QVERIFY(clickMove(session, 1, 0));
    QVERIFY(session.isTubeComplete(0));
    QCOMPARE(static_cast<int>(session.completionOrder().size()), 1);
    QVERIFY(session.canUndo());

    QVERIFY(session.undo());
    QCOMPARE(static_cast<int>(session.completionOrder().size()), 0);
    QVERIFY(!session.isTubeComplete(0));
    QCOMPARE(static_cast<int>(session.tubes()[0].size()), 3);
    QCOMPARE(static_cast<int>(session.tubes()[1].size()), 4);
    QCOMPARE(session.selected(), -1);
    QVERIFY(!session.canUndo());
}

void CoreRulesTest::undoWithEmptyHistoryDoesNothing() {
    SortingSession session(makeBoardPuzzle({"RRB", "BB", "B", "-"}));
    const BoardState before = session.state();
    QVERIFY(!session.canUndo());
    QVERIFY(!session.undo());
    QCOMPARE(session.state(), before);
}

void CoreRulesTest::restartRestoresInitialAndKeepsOrderType() {
    const std::optional<Puzzle> puzzle = makePuzzle(3, OrderType::Preference);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle);
    QVERIFY(replayRoute(session, {"AE", "AF", "BA", "BE", "BA"}));
    QVERIFY(session.completionOrder().size() == 1);
    QCOMPARE(session.completionOrder().front(), Color::Red);

    QVERIFY(session.restart());
    QCOMPARE(session.moveCount(), 0);
    QCOMPARE(static_cast<int>(session.completionOrder().size()), 0);
    QCOMPARE(session.selected(), -1);
    QCOMPARE(session.puzzle().type, OrderType::Preference);
    QVERIFY(session.state().tubes == puzzle->initialTubes);
}

void CoreRulesTest::referenceLevelOne() {
    const std::optional<Puzzle> puzzle = makePuzzle(1, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle);
    QVERIFY(replayRoute(session, referenceRoute(1, OrderType::Normal)));
    QVERIFY(session.isSolved());
    expectColors(session.completionOrder(), {Color::Red, Color::Blue});
    QVERIFY(session.canDeliver());
    QCOMPARE(session.orderChallengeStatus(), OrderChallengeStatus::NotApplicable);
}

void CoreRulesTest::referenceLevelTwo() {
    const std::optional<Puzzle> puzzle = makePuzzle(2, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle);
    QVERIFY(replayRoute(session, referenceRoute(2, OrderType::Normal)));
    QVERIFY(session.isSolved());
    expectColors(session.completionOrder(),
                 {Color::Green, Color::Red, Color::Blue});
    const std::optional<DeliveryResult> delivery = session.deliver();
    QVERIFY(delivery.has_value());
    QCOMPARE(delivery->baseReward, 30);
    QCOMPARE(delivery->tip(), 0);
    QCOMPARE(delivery->total(), 30);
}

void CoreRulesTest::referenceLevelThreePreference() {
    const std::optional<Puzzle> puzzle = makePuzzle(3, OrderType::Preference);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle, defaultChallenges(3, OrderType::Preference));
    QVERIFY(replayRoute(session, referenceRoute(3, OrderType::Preference)));
    QVERIFY(session.isSolved());
    expectColors(session.completionOrder(),
                 {Color::Red, Color::Green, Color::Yellow, Color::Blue});
    QCOMPARE(session.orderChallengeStatus(), OrderChallengeStatus::Met);
    QVERIFY(session.orderChallengeMet());
    const std::optional<DeliveryResult> delivery = session.deliver();
    QVERIFY(delivery.has_value());
    QCOMPARE(delivery->baseReward, 30);
    QCOMPARE(delivery->orderTip, 10);
    QCOMPARE(delivery->timingTip, 0);
    QCOMPARE(delivery->total(), 40);
}

void CoreRulesTest::referenceLevelThreeNormalConflicts() {
    const std::optional<Puzzle> puzzle = makePuzzle(3, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle, defaultChallenges(3, OrderType::Preference));

    const std::vector<std::string> route = referenceRoute(3, OrderType::Normal);
    QVERIFY(replayRoute(session, std::vector<std::string>(route.begin(), route.begin() + 10)));
    expectColors(session.completionOrder(), {Color::Red, Color::Blue});
    QCOMPARE(session.orderChallengeStatus(), OrderChallengeStatus::Conflict);

    QVERIFY(replayRoute(session, std::vector<std::string>(route.begin() + 10, route.end())));
    QVERIFY(session.isSolved());
    expectColors(session.completionOrder(),
                 {Color::Red, Color::Blue, Color::Green, Color::Yellow});
    QCOMPARE(session.orderChallengeStatus(), OrderChallengeStatus::Conflict);
    const std::optional<DeliveryResult> delivery = session.deliver();
    QVERIFY(delivery.has_value());
    QCOMPARE(delivery->orderTip, 0);
    QCOMPARE(delivery->total(), 30);
}

void CoreRulesTest::orderStatusRecoversAfterUndo() {
    const std::optional<Puzzle> puzzle = makePuzzle(3, OrderType::Preference);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle, defaultChallenges(3, OrderType::Preference));
    const std::vector<std::string> route = referenceRoute(3, OrderType::Normal);

    QVERIFY(replayRoute(session, std::vector<std::string>(route.begin(), route.begin() + 10)));
    QCOMPARE(session.orderChallengeStatus(), OrderChallengeStatus::Conflict);

    QVERIFY(session.undo());  // undo the move that completed blue
    expectColors(session.completionOrder(), {Color::Red});
    QCOMPARE(session.orderChallengeStatus(), OrderChallengeStatus::Pending);
    QVERIFY(!session.isSolved());

    QVERIFY(clickMove(session, 2, 4));  // C -> E completes blue again
    expectColors(session.completionOrder(), {Color::Red, Color::Blue});
    QCOMPARE(session.orderChallengeStatus(), OrderChallengeStatus::Conflict);
}

void CoreRulesTest::deliveryRequiresSolvedAndPaysOnce() {
    const std::optional<Puzzle> puzzle = makePuzzle(1, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle);
    QVERIFY(!session.deliver().has_value());

    QVERIFY(replayRoute(session, referenceRoute(1, OrderType::Normal)));
    QVERIFY(session.canDeliver());
    const std::optional<DeliveryResult> first = session.deliver();
    QVERIFY(first.has_value());
    QCOMPARE(first->total(), 30);
    QVERIFY(session.delivered());
    QVERIFY(!session.canDeliver());
    QVERIFY(!session.deliver().has_value());
    QVERIFY(!session.undo());
    QVERIFY(!session.restart());
}

void CoreRulesTest::levelThreeOrdersShareTheSameBoard() {
    const std::optional<Puzzle> normal = makePuzzle(3, OrderType::Normal);
    const std::optional<Puzzle> preference = makePuzzle(3, OrderType::Preference);
    QVERIFY(normal.has_value());
    QVERIFY(preference.has_value());
    QVERIFY(normal->initialTubes == preference->initialTubes);
    QCOMPARE(normal->baseReward, 30);
    QCOMPARE(preference->challengeTip, 10);
    // The order challenge is an independent toggle on level 3, so both order
    // types offer it; only the preference entry starts with it selected.
    QVERIFY(normal->offersOrderChallenge);
    QVERIFY(preference->offersOrderChallenge);
    QVERIFY(!defaultChallenges(3, OrderType::Normal).ordered);
    QVERIFY(defaultChallenges(3, OrderType::Preference).ordered);
}

void CoreRulesTest::levelCatalogIsValid() {
    QCOMPARE(levelCount(), kMaxLevel);
    QCOMPARE(static_cast<int>(levelDefinitions().size()), kFixedLevelCount);
    for (const LevelDefinition& level : levelDefinitions()) {
        QVERIFY(level.index >= 1);
        QCOMPARE(static_cast<int>(level.tubePatterns.size()), level.index <= 2 ? level.index + 2 : 6);
        QCOMPARE(level.baseReward, 30);
        const std::optional<Puzzle> normal = makePuzzle(level.index, OrderType::Normal);
        QVERIFY(normal.has_value());
        if (!level.offersOrderChallenge) {
            QVERIFY(!makePuzzle(level.index, OrderType::Preference).has_value());
        } else {
            QVERIFY(makePuzzle(level.index, OrderType::Preference).has_value());
        }
    }
    QVERIFY(findLevel(4) == nullptr);
    QVERIFY(makePuzzle(4, OrderType::Normal).has_value());
    QVERIFY(makePuzzle(4, OrderType::Preference).has_value());
    QVERIFY(!makePuzzle(0, OrderType::Normal).has_value());
    QVERIFY(!parseTubePattern("RRRRR").has_value());
    QVERIFY(!parseTubePattern("RX").has_value());
    QVERIFY(parseTubePattern("-")->empty());
    QVERIFY(parseTubePattern("POCM")->size() == 4);
}

void CoreRulesTest::challengeDefaultsAndAvailability() {
    const std::optional<Puzzle> level1 = makePuzzle(1, OrderType::Normal);
    const std::optional<Puzzle> level3 = makePuzzle(3, OrderType::Normal);
    QVERIFY(level1.has_value());
    QVERIFY(level3.has_value());

    SortingSession first(*level1);
    QVERIFY(!first.challenges().any());
    QVERIFY(first.canChangeChallenges());
    QVERIFY(first.setChallenges(ChallengeOptions{true, true}));
    // Level 1 offers no order challenge, so the flag is clamped away.
    QVERIFY(first.challenges().timed);
    QVERIFY(!first.challenges().ordered);
    QCOMPARE(first.timeLimitSeconds(), 30);

    SortingSession third(*level3);
    QVERIFY(third.setChallenges(ChallengeOptions{false, true}));
    QCOMPARE(third.timeLimitSeconds(), 0);
    QVERIFY(third.setChallenges(ChallengeOptions{true, true}));
    QCOMPARE(third.timeLimitSeconds(), 120);
}

void CoreRulesTest::firstPickLocksChallengesAndStartsClock() {
    FakeClock clock;
    const std::optional<Puzzle> puzzle = makePuzzle(1, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle, ChallengeOptions{true, false}, clock.function());

    QVERIFY(!session.challengesLocked());
    QVERIFY(!session.timerRunning());
    QCOMPARE(session.elapsedMs(), 0);

    // Selecting a ball is the first valid pick: lock + start.
    QCOMPARE(session.clickTube(1).kind, MoveResult::Kind::Selected);
    QVERIFY(session.challengesLocked());
    QVERIFY(session.timerRunning());
    QVERIFY(!session.canChangeChallenges());
    QVERIFY(!session.setChallenges(ChallengeOptions{false, false}));

    clock.advance(2500);
    QCOMPARE(session.elapsedMs(), 2500);
    QCOMPARE(session.elapsedSeconds(), 3);
}

void CoreRulesTest::timedChallengeCanPauseAndResume() {
    FakeClock clock;
    const std::optional<Puzzle> puzzle = makePuzzle(3, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle, ChallengeOptions{true, false}, clock.function());

    QCOMPARE(session.clickTube(0).kind, MoveResult::Kind::Selected);
    clock.advance(4000);
    session.pauseClock();
    QVERIFY(!session.timerRunning());
    clock.advance(10000);  // shop detour must not count
    QCOMPARE(session.elapsedMs(), 4000);
    session.resumeClock();
    QVERIFY(session.timerRunning());
    clock.advance(2000);
    QCOMPARE(session.elapsedMs(), 6000);
    QVERIFY(!session.timedOut());
}

void CoreRulesTest::completionStopsClockAndUndoResumes() {
    FakeClock clock;
    const std::optional<Puzzle> puzzle = makePuzzle(1, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle, ChallengeOptions{true, false}, clock.function());

    QVERIFY(clickMove(session, 1, 0));
    clock.advance(3000);
    QVERIFY(clickMove(session, 2, 1));
    QVERIFY(session.isSolved());
    QVERIFY(!session.timerRunning());
    QCOMPARE(session.elapsedMs(), 3000);

    clock.advance(9000);  // time while the finished board waits is free
    QCOMPARE(session.elapsedMs(), 3000);

    QVERIFY(session.undo());
    QVERIFY(session.timerRunning());
    clock.advance(1500);
    QCOMPARE(session.elapsedMs(), 4500);
}

void CoreRulesTest::restartResetsClockAndUnlocksChallenges() {
    FakeClock clock;
    const std::optional<Puzzle> puzzle = makePuzzle(1, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle, ChallengeOptions{true, false}, clock.function());

    QVERIFY(clickMove(session, 1, 0));
    session.pauseClock();
    clock.advance(5000);
    QVERIFY(session.isTubeComplete(0));
    QVERIFY(session.setTubeShape(0, FireworkShape::Star));

    QVERIFY(session.restart());
    QCOMPARE(session.elapsedMs(), 0);
    QVERIFY(!session.timerRunning());
    QVERIFY(!session.challengesLocked());
    QVERIFY(session.canChangeChallenges());
    QVERIFY(session.challenges().timed);  // selection is kept, just editable
    QVERIFY(session.tubeShapes().empty());
    QCOMPARE(session.moveCount(), 0);
    QVERIFY(session.tubes() == puzzle->initialTubes);
}

void CoreRulesTest::timedOutStillDeliversBaseReward() {
    FakeClock clock;
    const std::optional<Puzzle> puzzle = makePuzzle(3, OrderType::Preference);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle, ChallengeOptions{true, true}, clock.function());

    QVERIFY(clickMove(session, 0, 4));
    clock.advance(121000);  // one second past the 120 s double-challenge limit
    session.pauseClock();
    session.resumeClock();
    QVERIFY(session.timedOut());

    QVERIFY(session.restart());
    clock.advance(1000);
    QVERIFY(replayRoute(session, referenceRoute(3, OrderType::Preference)));
    clock.advance(121000);  // clock is stopped at completion; this must not count
    QVERIFY(session.isSolved());
    QCOMPARE(session.orderChallengeStatus(), OrderChallengeStatus::Met);
    const std::optional<DeliveryResult> delivery = session.deliver();
    QVERIFY(delivery.has_value());
    QCOMPARE(delivery->timedChallenge, true);
    QCOMPARE(delivery->timedMet, true);
    QCOMPARE(delivery->timingTip, 10);
    QCOMPARE(delivery->orderTip, 10);
    QCOMPARE(delivery->total(), 50);

    // A run that really spends too long keeps only the order tip.
    FakeClock late;
    SortingSession overtime(*puzzle, ChallengeOptions{true, true}, late.function());
    QVERIFY(clickMove(overtime, 0, 4));
    late.advance(125000);
    QVERIFY(overtime.timedOut());
    QVERIFY(overtime.undo());
    QVERIFY(replayRoute(overtime, referenceRoute(3, OrderType::Preference)));
    const std::optional<DeliveryResult> lateDelivery = overtime.deliver();
    QVERIFY(lateDelivery.has_value());
    QCOMPARE(lateDelivery->timingTip, 0);
    QCOMPARE(lateDelivery->orderTip, 10);
    QCOMPARE(lateDelivery->total(), 40);
}

void CoreRulesTest::fourChallengeCombinationsPaySeparately() {
    const std::optional<Puzzle> puzzle = makePuzzle(3, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    const std::vector<ChallengeOptions> options = {
        ChallengeOptions{false, false},
        ChallengeOptions{true, false},
        ChallengeOptions{false, true},
        ChallengeOptions{true, true},
    };
    const std::vector<int> expectedTiming = {0, 10, 0, 10};
    const std::vector<int> expectedOrder = {0, 0, 10, 10};

    for (std::size_t index = 0; index < options.size(); ++index) {
        FakeClock clock;
        SortingSession session(*puzzle, options[index], clock.function());
        QVERIFY(replayRoute(session, referenceRoute(3, OrderType::Preference)));
        clock.advance(120000);  // completed; must not affect the timing tip
        const std::optional<DeliveryResult> delivery = session.deliver();
        QVERIFY(delivery.has_value());
        QCOMPARE(delivery->timingTip, expectedTiming[index]);
        QCOMPARE(delivery->orderTip, expectedOrder[index]);
        QCOMPARE(delivery->total(),
                 30 + expectedTiming[index] + expectedOrder[index]);
        QCOMPARE(session.timedOut(), false);
    }
}

void CoreRulesTest::perTubeShapesArePrunedByUndo() {
    const std::optional<Puzzle> puzzle = makePuzzle(1, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle);

    QVERIFY(!session.setTubeShape(0, FireworkShape::Star));  // not finished yet
    QVERIFY(clickMove(session, 1, 0));
    QCOMPARE(session.completedTubeFor(Color::Red), 0);
    QVERIFY(!session.setTubeShape(0, FireworkShape::Text));
    QVERIFY(session.setTubeShape(0, FireworkShape::Star));
    QCOMPARE(session.tubeShape(0), FireworkShape::Star);
    QVERIFY(session.tubeText(0).empty());

    QVERIFY(clickMove(session, 2, 1));
    QCOMPARE(session.completedTubeFor(Color::Blue), 1);
    QVERIFY(session.setTubeShape(1, FireworkShape::Text, "新年"));
    QCOMPARE(session.tubeShape(1), FireworkShape::Text);
    QCOMPARE(session.tubeText(1), std::string("新年"));

    // Undoing the blue completion removes only the blue override.
    QVERIFY(session.undo());
    QCOMPARE(session.tubeShape(0), FireworkShape::Star);
    QCOMPARE(session.tubeShape(1), FireworkShape::Default);
    QVERIFY(session.tubeText(0).empty());
    QVERIFY(session.tubeText(1).empty());
    QVERIFY(session.completionOrder().size() == 1);

    QVERIFY(session.setTubeShape(0, FireworkShape::Default));
    QCOMPARE(session.tubeShape(0), FireworkShape::Default);
    QVERIFY(session.tubeText(0).empty());

    QVERIFY(session.undo());
    QVERIFY(session.tubeShapes().empty());
    QVERIFY(session.completionOrder().empty());
}

void CoreRulesTest::perTubeTextPhrasesSurviveSnapshotAndUndo() {
    const std::optional<Puzzle> puzzle = makePuzzle(2, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle);
    QVERIFY(replayRoute(session, referenceRoute(2, OrderType::Normal)));
    QVERIFY(session.isSolved());
    QCOMPARE(session.completionOrder().size(), std::size_t(3));

    std::vector<int> tubes;
    for (Color color : session.completionOrder()) {
        const int tube = session.completedTubeFor(color);
        QVERIFY(tube >= 0);
        tubes.push_back(tube);
    }
    QVERIFY(session.setTubeShape(tubes[0], FireworkShape::Text, "新年"));
    QVERIFY(session.setTubeShape(tubes[1], FireworkShape::Text, "夏夜"));
    QVERIFY(session.setTubeShape(tubes[2], FireworkShape::Text, "花火"));
    QCOMPARE(session.tubeShape(tubes[0]), FireworkShape::Text);
    QCOMPARE(session.tubeShape(tubes[1]), FireworkShape::Text);
    QCOMPARE(session.tubeShape(tubes[2]), FireworkShape::Text);
    QCOMPARE(session.tubeText(tubes[0]), std::string("新年"));
    QCOMPARE(session.tubeText(tubes[1]), std::string("夏夜"));
    QCOMPARE(session.tubeText(tubes[2]), std::string("花火"));

    const RunSnapshot snapshot = session.snapshot();
    QCOMPARE(static_cast<int>(snapshot.tubeShapes.size()), 3);
    bool sawNewYear = false;
    bool sawSummer = false;
    bool sawFlower = false;
    for (const TubeShapeRecord& record : snapshot.tubeShapes) {
        if (record.tube == tubes[0]) {
            QCOMPARE(record.text, std::string("新年"));
            sawNewYear = true;
        }
        if (record.tube == tubes[1]) {
            QCOMPARE(record.text, std::string("夏夜"));
            sawSummer = true;
        }
        if (record.tube == tubes[2]) {
            QCOMPARE(record.text, std::string("花火"));
            sawFlower = true;
        }
    }
    QVERIFY(sawNewYear);
    QVERIFY(sawSummer);
    QVERIFY(sawFlower);

    SortingSession restored(*puzzle);
    QVERIFY(restored.restoreRun(snapshot));
    QCOMPARE(restored.tubeShape(tubes[0]), FireworkShape::Text);
    QCOMPARE(restored.tubeShape(tubes[1]), FireworkShape::Text);
    QCOMPARE(restored.tubeText(tubes[0]), std::string("新年"));
    QCOMPARE(restored.tubeText(tubes[1]), std::string("夏夜"));

    // Restoring the default removes the phrase, not the shape of another tube.
    QVERIFY(restored.setTubeShape(tubes[0], FireworkShape::Default));
    QCOMPARE(restored.tubeShape(tubes[0]), FireworkShape::Default);
    QVERIFY(restored.tubeText(tubes[0]).empty());
    QCOMPARE(restored.tubeShape(tubes[1]), FireworkShape::Text);
    QCOMPARE(restored.tubeText(tubes[1]), std::string("夏夜"));

    // Undo removes only the configuration of the tube whose completion is undone.
    QVERIFY(session.undo());
    QVERIFY(!session.isTubeComplete(tubes[2]));
    QCOMPARE(session.tubeShape(tubes[2]), FireworkShape::Default);
    QCOMPARE(session.tubeShape(tubes[0]), FireworkShape::Text);
    QCOMPARE(session.tubeShape(tubes[1]), FireworkShape::Text);
    QCOMPARE(session.tubeText(tubes[0]), std::string("新年"));
    QCOMPARE(session.tubeText(tubes[1]), std::string("夏夜"));
    QVERIFY(session.tubeText(tubes[2]).empty());
}

void CoreRulesTest::runSnapshotRoundTrip() {
    FakeClock clock;
    const std::optional<Puzzle> puzzle = makePuzzle(2, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle, ChallengeOptions{true, false}, clock.function());
    QVERIFY(replayRoute(session, {"AD", "CD", "AC"}));
    clock.advance(2500);
    QVERIFY(session.completionOrder().size() == 1);
    const int completed = session.completedTubeFor(session.completionOrder().front());
    QVERIFY(completed >= 0);
    QVERIFY(session.setTubeShape(completed, FireworkShape::Star));

    const RunSnapshot snapshot = session.snapshot();
    QCOMPARE(snapshot.level, 2);
    QCOMPARE(snapshot.type, OrderType::Normal);
    QVERIFY(snapshot.challenges.timed);
    QVERIFY(snapshot.locked);
    QCOMPARE(snapshot.elapsedMs, 2500);
    QCOMPARE(static_cast<int>(snapshot.moves.size()), 3);
    QCOMPARE(static_cast<int>(snapshot.tubeShapes.size()), 1);

    FakeClock reloadedClock;
    SortingSession restored(*puzzle, ChallengeOptions{}, reloadedClock.function());
    QVERIFY(restored.restoreRun(snapshot));
    QCOMPARE(restored.state(), session.state());
    QCOMPARE(restored.challenges(), session.challenges());
    QVERIFY(restored.challengesLocked());
    QVERIFY(restored.timerRunning());
    QCOMPARE(restored.elapsedMs(), 2500);
    QCOMPARE(restored.tubeShape(completed), FireworkShape::Star);
    QCOMPARE(static_cast<int>(restored.moves().size()), 3);
    QVERIFY(restored.canUndo());
    reloadedClock.advance(1000);
    QCOMPARE(restored.elapsedMs(), 3500);
}

void CoreRulesTest::malformedRunIsRejected() {
    const std::optional<Puzzle> puzzle = makePuzzle(1, OrderType::Normal);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle);

    RunSnapshot snapshot;
    snapshot.level = 1;
    snapshot.type = OrderType::Normal;
    snapshot.moves = {MoveRecord{0, 1}};  // illegal first move

    QVERIFY(!session.restoreRun(snapshot));
    QVERIFY(session.state().tubes == puzzle->initialTubes);
    QVERIFY(session.moves().empty());

    RunSnapshot wrongLevel;
    wrongLevel.level = 2;
    QVERIFY(!session.restoreRun(wrongLevel));
}

void CoreRulesTest::challengeTimeLimits() {
    QCOMPARE(challengeTimeLimitSeconds(1, ChallengeOptions{false, false}), 0);
    QCOMPARE(challengeTimeLimitSeconds(1, ChallengeOptions{true, false}), 30);
    QCOMPARE(challengeTimeLimitSeconds(2, ChallengeOptions{true, false}), 60);
    QCOMPARE(challengeTimeLimitSeconds(3, ChallengeOptions{true, false}), 90);
    QCOMPARE(challengeTimeLimitSeconds(3, ChallengeOptions{true, true}), 120);
    QCOMPARE(challengeTimeLimitSeconds(3, ChallengeOptions{false, true}), 0);

    const std::optional<GeneratedLevelInfo> generated =
        generatedLevelInfo(4);
    QVERIFY(generated.has_value());
    const int timed = std::max(90, generated->referenceSteps * 6);
    QCOMPARE(challengeTimeLimitSeconds(4, ChallengeOptions{true, false}), timed);
    QCOMPARE(challengeTimeLimitSeconds(4, ChallengeOptions{true, true}), timed + 30);
    QCOMPARE(challengeTimeLimitSeconds(4, ChallengeOptions{false, true}), 0);
}

void CoreRulesTest::progressDefaultsAndPurchases() {
    ProgressState state = newProgress();
    QCOMPARE(state.version, kSaveVersion);
    QCOMPARE(state.balance, 0);
    QCOMPARE(state.maxUnlockedLevel, 1);
    QVERIFY(state.ownedItems.empty());
    QVERIFY(state.equippedItems.empty());

    QCOMPARE(evaluatePurchase(state, kLampItemId).error, PurchaseError::InsufficientFunds);
    QCOMPARE(evaluatePurchase(state, "missing").error, PurchaseError::UnknownItem);

    state.balance = 30;
    const PurchaseEvaluation lamp = evaluatePurchase(state, kLampItemId);
    QVERIFY(lamp.ok());
    QCOMPARE(lamp.candidate.balance, 0);
    QVERIFY(ownsLamp(lamp.candidate));
    QVERIFY(isEquipped(lamp.candidate, kLampItemId));
    QVERIFY(!ownsStar(lamp.candidate));
    QCOMPARE(state.balance, 30);  // pure evaluation

    const PurchaseEvaluation again = evaluatePurchase(lamp.candidate, kLampItemId);
    QCOMPARE(again.error, PurchaseError::AlreadyOwned);
    const PurchaseEvaluation star = evaluatePurchase(lamp.candidate, kStarItemId);
    QCOMPARE(star.error, PurchaseError::InsufficientFunds);
}

void CoreRulesTest::shopCatalogHasSixItemsAndScenes() {
    QCOMPARE(static_cast<int>(shopItems().size()), 12);
    QCOMPARE(findShopItem(kLampItemId)->price, 30);
    QCOMPARE(findShopItem(kStarItemId)->price, 30);
    QCOMPARE(findShopItem(kWoodItemId)->price, 15);
    QCOMPARE(findShopItem(kWrapperItemId)->price, 15);
    QCOMPARE(findShopItem(kLakeItemId)->price, 45);
    QCOMPARE(findShopItem(kTextItemId)->price, 45);

    QCOMPARE(findShopItem(kLampItemId)->scene, ShopScene::Shop);
    QCOMPARE(findShopItem(kWoodItemId)->scene, ShopScene::Shop);
    QCOMPARE(findShopItem(kStarItemId)->scene, ShopScene::Show);
    QCOMPARE(findShopItem(kTextItemId)->scene, ShopScene::Text);
    QCOMPARE(findShopItem(kWrapperItemId)->scene, ShopScene::Craft);
    QCOMPARE(findShopItem(kLakeItemId)->scene, ShopScene::Show);

    QVERIFY(isShapeItem(kStarItemId));
    QVERIFY(isShapeItem(kTextItemId));
    QVERIFY(!isShapeItem(kLampItemId));
    QVERIFY(isKnownItem(kWoodItemId));
    QVERIFY(!isKnownItem("unknown"));
}

void CoreRulesTest::equipmentCanBeUnequippedAndReequipped() {
    ProgressState state = newProgress();
    state.balance = 200;
    QVERIFY(!equipItem(state, kLampItemId));  // not owned yet
    const PurchaseEvaluation lamp = evaluatePurchase(state, kLampItemId);
    QVERIFY(lamp.ok());
    state = lamp.candidate;

    QVERIFY(unequipItem(state, kLampItemId));
    QVERIFY(!isEquipped(state, kLampItemId));
    QVERIFY(ownsLamp(state));
    QVERIFY(!unequipItem(state, kStarItemId));
    QVERIFY(equipItem(state, kLampItemId));
    QVERIFY(isEquipped(state, kLampItemId));

    // Equipment is a subset of ownership, also after normalisation.
    state.equippedItems.insert(kStarItemId);
    normalizeEquipment(state);
    QVERIFY(!isEquipped(state, kStarItemId));
}

void CoreRulesTest::customTextValidation() {
    QCOMPARE(validateCustomText(""), TextValidation::Empty);
    QCOMPARE(validateCustomText("烟花"), TextValidation::Ok);
    QCOMPARE(validateCustomText("六字烟花好美"), TextValidation::Ok);
    QCOMPARE(validateCustomText("abcdef"), TextValidation::Ok);
    QCOMPARE(validateCustomText("abcdefg"), TextValidation::TooLong);
    QCOMPARE(validateCustomText("七彩烟花超长句"), TextValidation::TooLong);
    QCOMPARE(validateCustomText("   "), TextValidation::NotDisplayable);
    QCOMPARE(validateCustomText("\t烟花"), TextValidation::NotDisplayable);
    QCOMPARE(validateCustomText("烟花\n"), TextValidation::NotDisplayable);
    QCOMPARE(validateCustomText("\xE2\x80\x8B"), TextValidation::NotDisplayable);
    QCOMPARE(customTextLength("烟花"), 2);
    QCOMPARE(customTextLength("abcdef"), 6);
}

void CoreRulesTest::customTextCollectionsChargePerPhrase() {
    ProgressState state = newProgress();
    state.balance = 135;

    PurchaseEvaluation invalid = evaluatePurchase(state, kTextItemId, "  ");
    QCOMPARE(invalid.error, PurchaseError::InvalidText);
    invalid = evaluatePurchase(state, kTextItemId, "七彩烟花超长句");
    QCOMPARE(invalid.error, PurchaseError::InvalidText);
    invalid = evaluatePurchase(state, kTextItemId, "烟\n花");
    QCOMPARE(invalid.error, PurchaseError::InvalidText);
    invalid = evaluatePurchase(state, kTextItemId, "\xE2\x80\x8B");
    QCOMPARE(invalid.error, PurchaseError::InvalidText);
    QCOMPARE(state.balance, 135);
    QVERIFY(!ownsItem(state, kTextItemId));

    const PurchaseEvaluation bought = evaluatePurchase(state, kTextItemId, " 新年 ");
    QVERIFY(bought.ok());
    QCOMPARE(bought.candidate.balance, 90);
    QVERIFY(ownsItem(bought.candidate, kTextItemId));
    QVERIFY(isEquipped(bought.candidate, kTextItemId));
    QVERIFY(textPhrasesFor(bought.candidate, kTextItemId) ==
            std::vector<std::string>{"新年"});

    const PurchaseEvaluation duplicate =
        evaluatePurchase(bought.candidate, kTextItemId, " 新年 ");
    QCOMPARE(duplicate.error, PurchaseError::AlreadyCollected);
    QCOMPARE(bought.candidate.balance, 90);
    QCOMPARE(textPhrasesFor(bought.candidate, kTextItemId).size(), std::size_t(1));

    const PurchaseEvaluation second =
        evaluatePurchase(bought.candidate, kTextItemId, "夏夜");
    QVERIFY(second.ok());
    QCOMPARE(second.candidate.balance, 45);
    QVERIFY(textPhrasesFor(second.candidate, kTextItemId) ==
            (std::vector<std::string>{"新年", "夏夜"}));
    QVERIFY(textPhrasesFor(bought.candidate, kTextItemId) ==
            std::vector<std::string>{"新年"});  // pure evaluation

    const PurchaseEvaluation letter =
        evaluatePurchase(second.candidate, kLetterItemId, "新年");
    QVERIFY(letter.ok());
    QCOMPARE(letter.candidate.balance, 0);
    QVERIFY(ownsItem(letter.candidate, kLetterItemId));
    QVERIFY(isEquipped(letter.candidate, kLetterItemId));
    QVERIFY(!isEquipped(letter.candidate, kTextItemId));
    QVERIFY(textPhrasesFor(letter.candidate, kLetterItemId) ==
            std::vector<std::string>{"新年"});
    QVERIFY(textPhrasesFor(letter.candidate, kTextItemId) ==
            (std::vector<std::string>{"新年", "夏夜"}));

    // A duplicate is reported before the balance check, so a collected phrase
    // stays free to reuse at a zero balance.
    const PurchaseEvaluation freeReuse =
        evaluatePurchase(letter.candidate, kLetterItemId, " 新年 ");
    QCOMPARE(freeReuse.error, PurchaseError::AlreadyCollected);
    QVERIFY(ownsTextPhrase(letter.candidate, kLetterItemId, "新年"));
    QVERIFY(ownsTextPhrase(letter.candidate, kTextItemId, "夏夜"));

    const PurchaseEvaluation tooExpensive =
        evaluatePurchase(letter.candidate, kLetterItemId, "花火");
    QCOMPARE(tooExpensive.error, PurchaseError::InsufficientFunds);
    QCOMPARE(letter.candidate.balance, 0);
    QVERIFY(!ownsTextPhrase(letter.candidate, kLetterItemId, "花火"));

    ProgressState lampState = newProgress();
    lampState.balance = 60;
    const PurchaseEvaluation lamp = evaluatePurchase(lampState, kLampItemId);
    QVERIFY(lamp.ok());
    const PurchaseEvaluation lampAgain =
        evaluatePurchase(lamp.candidate, kLampItemId);
    QCOMPARE(lampAgain.error, PurchaseError::AlreadyOwned);
    QCOMPARE(lamp.candidate.balance, 30);

    // An existing style accepts fresh phrases for the same price as a first one.
    ProgressState ownedText = newProgress();
    ownedText.balance = 45;
    ownedText.ownedItems = {kTextItemId};
    ownedText.equippedItems = {kTextItemId};
    ownedText.textPhrases[kTextItemId] = {"新年"};
    const PurchaseEvaluation extra =
        evaluatePurchase(ownedText, kTextItemId, "夏夜");
    QVERIFY(extra.ok());
    QCOMPARE(extra.candidate.balance, 0);
    QVERIFY(textPhrasesFor(extra.candidate, kTextItemId) ==
            (std::vector<std::string>{"新年", "夏夜"}));
}

void CoreRulesTest::allItemsCanBePurchasedEquippedAndRemoved() {
    ProgressState state = newProgress();
    state.balance = 400;

    int spent = 0;
    for (const ShopItem& item : shopItems()) {
        const std::string text = item.category == Category::Text ? std::string("新年")
                                                        : std::string();
        const PurchaseEvaluation evaluation = evaluatePurchase(state, item.id, text);
        QVERIFY2(evaluation.ok(), item.id.c_str());
        QCOMPARE(evaluation.candidate.balance, state.balance - item.price);
        QVERIFY(ownsItem(evaluation.candidate, item.id));
        QVERIFY(isEquipped(evaluation.candidate, item.id));
        state = evaluation.candidate;
        for (const auto& other : shopItems())
            if (other.category == item.category && other.id != item.id)
                QVERIFY(!isEquipped(state, other.id));
        spent += item.price;
    }
    QCOMPARE(state.balance, 400 - spent);
    QCOMPARE(static_cast<int>(state.ownedItems.size()), 12);
    QCOMPARE(static_cast<int>(state.equippedItems.size()), 6);
    QVERIFY(ownsTextPhrase(state, kTextItemId, "新年"));
    QVERIFY(ownsTextPhrase(state, kLetterItemId, "新年"));

    for (const ShopItem& item : shopItems()) {
        QVERIFY(unequipItem(state, item.id));
        QVERIFY(!isEquipped(state, item.id));
        QVERIFY(ownsItem(state, item.id));
        QVERIFY(equipItem(state, item.id));
        QVERIFY(isEquipped(state, item.id));
    }
}

void CoreRulesTest::deliveryUnlocksLevelsAndCaps() {
    ProgressState state = newProgress();
    state = applyDelivery(state, 1, 30, 3).value();
    QCOMPARE(state.balance, 30);
    QCOMPARE(state.maxUnlockedLevel, 2);
    state = applyDelivery(state, 2, 30, 3).value();
    QCOMPARE(state.balance, 60);
    QCOMPARE(state.maxUnlockedLevel, 3);

    state.balance = 100;
    const PurchaseEvaluation lamp = evaluatePurchase(state, kLampItemId);
    QVERIFY(lamp.ok());
    const PurchaseEvaluation star = evaluatePurchase(lamp.candidate, kStarItemId);
    QVERIFY(star.ok());
    QCOMPARE(star.candidate.balance, 40);

    state = applyDelivery(state, 3, 50, 3).value();
    QCOMPARE(state.balance, 150);
    QCOMPARE(state.maxUnlockedLevel, 3);
    state = applyDelivery(state, 3, 50, 3).value();
    QCOMPARE(state.balance, 200);
    QCOMPARE(state.maxUnlockedLevel, 3);
}

void CoreRulesTest::eightColorRoundTrip() {
    std::set<char> codes;
    std::set<std::string> names;
    for (int index = 0; index < kPlayableColorCount; ++index) {
        const Color color = static_cast<Color>(index);
        QVERIFY(isPlayableColor(color));
        const char code = colorCode(color);
        QVERIFY(code != '-');
        codes.insert(code);
        const std::optional<Color> upper = colorFromCode(code);
        QVERIFY(upper.has_value());
        QCOMPARE(*upper, color);
        const char lower = static_cast<char>(
            code >= 'A' && code <= 'Z' ? code - 'A' + 'a' : code);
        const std::optional<Color> fromLower = colorFromCode(lower);
        QVERIFY(fromLower.has_value());
        QCOMPARE(*fromLower, color);
        const std::string name = colorName(color);
        QVERIFY(!name.empty());
        QVERIFY(name != "none");
        names.insert(name);
    }
    QCOMPARE(static_cast<int>(codes.size()), kPlayableColorCount);
    QCOMPARE(static_cast<int>(names.size()), kPlayableColorCount);
    QVERIFY(!colorFromCode('-').has_value());
    QVERIFY(!colorFromCode('X').has_value());
}

void CoreRulesTest::generatedOrderUsesDynamicEnds() {
    const std::optional<GeneratedLevelInfo> info = generatedLevelInfo(4);
    QVERIFY(info.has_value());
    const Puzzle puzzle = puzzleFromGenerated(*info);
    const std::vector<MoveRecord> route = referenceMoves(4, OrderType::Normal);
    QVERIFY(!route.empty());
    QCOMPARE(static_cast<int>(route.size()), info->referenceSteps);

    SortingSession ordered(puzzle, ChallengeOptions{false, true});
    QVERIFY(ordered.replayMoves(route));
    QVERIFY(ordered.isSolved());
    QCOMPARE(ordered.orderChallengeStatus(), OrderChallengeStatus::Met);
    QCOMPARE(ordered.completionOrder().front(), puzzle.orderFirstColor);
    QCOMPARE(ordered.completionOrder().back(), puzzle.orderLastColor);
    QCOMPARE(ordered.completionOrder().front(), info->firstColor);
    QCOMPARE(ordered.completionOrder().back(), info->lastColor);

    // Making the second completed colour the required last colour creates an
    // immediate dynamic conflict; undoing that completion returns to pending.
    Puzzle wrongLast = puzzle;
    wrongLast.orderLastColor = info->completionOrder[1];
    SortingSession conflict(wrongLast, ChallengeOptions{false, true});
    std::size_t index = 0;
    for (; index < route.size(); ++index) {
        QVERIFY(conflict.replayMoves({route[index]}));
        if (conflict.completionOrder().size() >= 2) {
            break;
        }
    }
    QVERIFY(index < route.size());
    QCOMPARE(conflict.completionOrder().size(), std::size_t(2));
    QCOMPARE(conflict.orderChallengeStatus(), OrderChallengeStatus::Conflict);
    QVERIFY(conflict.undo());
    QCOMPARE(conflict.completionOrder().size(), std::size_t(1));
    QCOMPARE(conflict.orderChallengeStatus(), OrderChallengeStatus::Pending);
    QVERIFY(conflict.replayMoves(
        std::vector<MoveRecord>(route.begin() + static_cast<long>(index),
                                route.end())));
    QVERIFY(conflict.isSolved());
    QCOMPARE(conflict.orderChallengeStatus(), OrderChallengeStatus::Conflict);

    // A first colour that differs from the requirement also conflicts
    // immediately and can be undone back to pending.
    Puzzle wrongFirst = puzzle;
    wrongFirst.orderFirstColor = info->completionOrder[1];
    SortingSession firstConflict(wrongFirst, ChallengeOptions{false, true});
    for (const MoveRecord& move : route) {
        QVERIFY(firstConflict.replayMoves({move}));
        if (!firstConflict.completionOrder().empty()) {
            break;
        }
    }
    QCOMPARE(firstConflict.completionOrder().size(), std::size_t(1));
    QCOMPARE(firstConflict.orderChallengeStatus(),
             OrderChallengeStatus::Conflict);
    QVERIFY(firstConflict.undo());
    QVERIFY(firstConflict.completionOrder().empty());
    QCOMPARE(firstConflict.orderChallengeStatus(),
             OrderChallengeStatus::Pending);
}

void CoreRulesTest::generatedLevelsSolveNormallyAndOrdered() {
    for (int level = 4; level <= 1003; ++level) {
        const std::optional<GeneratedLevelInfo> info =
            generatedLevelInfo(level);
        QVERIFY2(info.has_value(),
                 qPrintable(QStringLiteral("missing generated level %1").arg(level)));
        QCOMPARE(levelColorCount(level), info->colorCount);
        QVERIFY(levelColorCount(level) >= 4 && levelColorCount(level) <= 8);
        QCOMPARE(static_cast<int>(info->initialTubes.size()),
                 info->colorCount + 2);

        int empty = 0;
        std::map<Color, int> counts;
        for (const Tube& tube : info->initialTubes) {
            if (tube.empty()) {
                ++empty;
                continue;
            }
            QCOMPARE(static_cast<int>(tube.size()), kTubeCapacity);
            bool mixed = false;
            for (std::size_t ball = 1; ball < tube.size(); ++ball) {
                if (tube[ball] != tube[ball - 1]) {
                    mixed = true;
                }
            }
            QVERIFY2(mixed, qPrintable(QStringLiteral("not mixed at %1").arg(level)));
            for (Color color : tube) {
                ++counts[color];
            }
        }
        QCOMPARE(empty, 2);
        QCOMPARE(static_cast<int>(counts.size()), info->colorCount);
        for (const auto& entry : counts) {
            QCOMPARE(entry.second, kTubeCapacity);
        }
        QVERIFY(info->firstColor != info->lastColor);
        QVERIFY(info->referenceSteps > 0);
        QCOMPARE(static_cast<int>(info->route.size()), info->referenceSteps);

        const std::optional<Puzzle> normal = makePuzzle(level, OrderType::Normal);
        const std::optional<Puzzle> preference =
            makePuzzle(level, OrderType::Preference);
        QVERIFY2(normal.has_value(),
                 qPrintable(QStringLiteral("missing normal puzzle %1").arg(level)));
        QVERIFY2(preference.has_value(),
                 qPrintable(QStringLiteral("missing ordered puzzle %1").arg(level)));
        QVERIFY(normal->initialTubes == preference->initialTubes);
        QCOMPARE(normal->orderFirstColor, info->firstColor);
        QCOMPARE(normal->orderLastColor, info->lastColor);
        QCOMPARE(preference->orderFirstColor, info->firstColor);
        QCOMPARE(preference->orderLastColor, info->lastColor);
        QVERIFY(normal->offersOrderChallenge);
        QVERIFY(preference->offersOrderChallenge);
        QCOMPARE(normal->colorCount, info->colorCount);
        QCOMPARE(normal->baseReward, 30);

        SortingSession plainSession(*normal);
        QVERIFY2(replayRoute(plainSession, referenceRoute(level, OrderType::Normal)),
                 qPrintable(QStringLiteral("normal route failed at %1").arg(level)));
        QVERIFY(plainSession.isSolved());
        QCOMPARE(plainSession.completionOrder().front(), info->firstColor);
        QCOMPARE(plainSession.completionOrder().back(), info->lastColor);
        QVERIFY(plainSession.canDeliver());

        SortingSession orderedSession(*preference, ChallengeOptions{false, true});
        QVERIFY2(replayRoute(orderedSession,
                             referenceRoute(level, OrderType::Preference)),
                 qPrintable(QStringLiteral("ordered route failed at %1").arg(level)));
        QVERIFY(orderedSession.isSolved());
        QCOMPARE(orderedSession.orderChallengeStatus(), OrderChallengeStatus::Met);
        const std::optional<DeliveryResult> delivery = orderedSession.deliver();
        QVERIFY(delivery.has_value());
        QCOMPARE(delivery->orderTip, kChallengeTip);
        QCOMPARE(delivery->timingTip, 0);
    }
}

void CoreRulesTest::generatedFallbackAndSignatureSamples() {
    for (int level : {4, 56, 1003}) {
        const std::optional<GeneratedLevelInfo> fallback =
            generatedLevelInfo(level, 0);
        QVERIFY2(fallback.has_value(),
                 qPrintable(QStringLiteral("fallback missing at %1").arg(level)));
        QVERIFY(fallback->usedFallback);
        QCOMPARE(fallback->candidatesTried, 0);
        QCOMPARE(fallback->colorCount, levelColorCount(level));
        QCOMPARE(static_cast<int>(fallback->initialTubes.size()),
                 levelColorCount(level) + 2);
        const Puzzle puzzle = puzzleFromGenerated(*fallback);
        SortingSession session(puzzle, ChallengeOptions{false, true});
        QVERIFY(session.replayMoves(fallback->route));
        QVERIFY(session.isSolved());
        QCOMPARE(session.orderChallengeStatus(), OrderChallengeStatus::Met);
        QCOMPARE(session.completionOrder().front(), fallback->firstColor);
        QCOMPARE(session.completionOrder().back(), fallback->lastColor);
    }

    const std::map<int, std::string> expected = {
        {4, "2660ef13aad84349"},
        {10, "da7c973b3b448fc1"},
        {11, "71543bb52aec90ea"},
        {21, "da268ccdceabce63"},
        {31, "9e2db89fb7efab2b"},
        {41, "c44abefc0ed15f32"},
        {46, "ead6aef54e463201"},
        {56, "af57383b13738cd7"},
        {1003, "b4d3aee32ec41e0f"},
    };
    for (const auto& entry : expected) {
        const std::string signature = generatedLevelSignature(entry.first);
        QCOMPARE(signature, entry.second);
        QCOMPARE(generatedLevelSignature(entry.first), signature);
    }

    for (int level : {20000, kMaxLevel - 1, kMaxLevel}) {
        const auto puzzle = makePuzzle(level, OrderType::Normal);
        QVERIFY(puzzle.has_value());
        SortingSession session(*puzzle, ChallengeOptions{false, true});
        QVERIFY(session.replayMoves(referenceMoves(level, OrderType::Normal)));
        QVERIFY(session.isSolved());
        QCOMPARE(session.orderChallengeStatus(), OrderChallengeStatus::Met);
    }
}

void CoreRulesTest::generatedDifficultyStatsAndTimeLimits() {
    QCOMPARE(levelColorCount(4), 4);
    QCOMPARE(levelColorCount(10), 4);
    QCOMPARE(levelColorCount(11), 5);
    QCOMPARE(levelColorCount(20), 5);
    QCOMPARE(levelColorCount(21), 6);
    QCOMPARE(levelColorCount(30), 6);
    QCOMPARE(levelColorCount(31), 7);
    QCOMPARE(levelColorCount(40), 7);
    const std::vector<int> cycle = {6, 7, 7, 8, 8};
    for (int level = 41; level <= 65; ++level) {
        QCOMPARE(levelColorCount(level),
                 cycle[static_cast<std::size_t>(((level - 41) / 5) % 5)]);
    }
    QCOMPARE(levelColorCount(kMaxLevel), 7);
    QCOMPARE(levelColorCount(0), 0);
    QCOMPARE(levelMixingTarget(4), 5);
    QCOMPARE(levelMixingTarget(11), 6);
    QCOMPARE(levelMixingTarget(21), 7);
    QCOMPARE(levelMixingTarget(31), 9);
    QCOMPARE(levelMixingTarget(41), 7);

    std::map<int, std::pair<int, std::pair<int, int>>> stages;
    int fallback = 0;
    int duplicateCount = 0;
    for (int level = 4; level <= 1003; ++level) {
        const std::optional<GeneratedLevelInfo> info =
            generatedLevelInfo(level);
        QVERIFY(info.has_value());
        if (info->usedFallback) {
            ++fallback;
        }
        const int stage = stageStartFor(level);
        auto& entry = stages[stage];
        if (level == stage) {
            entry.first = info->mixing;
        } else {
            entry.second.first += info->mixing;
            ++entry.second.second;
        }

        for (int previous = std::max(4, level - 8); previous < level; ++previous) {
            const std::optional<GeneratedLevelInfo> old =
                generatedLevelInfo(previous);
            QVERIFY(old.has_value());
            if (old->colorCount != info->colorCount) {
                continue;
            }
            if (isColorAndTubePermutation(info->initialTubes,
                                          old->initialTubes,
                                          info->colorCount)) {
                ++duplicateCount;
                QFAIL(qPrintable(QStringLiteral("level %1 duplicates %2")
                                     .arg(level)
                                     .arg(previous)));
            }
        }

        const int steps = info->referenceSteps;
        const int timed = std::max(90, steps * 6);
        QCOMPARE(challengeTimeLimitSeconds(level, ChallengeOptions{true, false}),
                 timed);
        QCOMPARE(challengeTimeLimitSeconds(level, ChallengeOptions{true, true}),
                 timed + 30);
        QCOMPARE(challengeTimeLimitSeconds(level, ChallengeOptions{false, true}), 0);
    }
    for (const auto& [stage, data] : stages) {
        Q_UNUSED(stage);
        QVERIFY(data.second.second > 0);
        QVERIFY2(data.first * data.second.second < data.second.first,
                 qPrintable(QStringLiteral("stage %1 first mixing is not lower")
                                .arg(stage)));
    }
    QCOMPARE(duplicateCount, 0);
    QCOMPARE(fallback, 0);
    qInfo("generated 4..1003: fallback=%d/1000 duplicate-rate=0", fallback);
}

void CoreRulesTest::deliveryContinuesBeyondFixedLevels() {
    ProgressState state = newProgress();
    state = applyDelivery(state, 3, 30, kMaxLevel).value();
    QCOMPARE(state.maxUnlockedLevel, 4);
    QCOMPARE(state.balance, 30);
    state = applyDelivery(state, 4, 30, kMaxLevel).value();
    QCOMPARE(state.maxUnlockedLevel, 5);
    state = applyDelivery(state, 1003, 30, kMaxLevel).value();
    QCOMPARE(state.maxUnlockedLevel, 1004);
    state = applyDelivery(state, 1004, 30, kMaxLevel).value();
    QCOMPARE(state.maxUnlockedLevel, 1005);

    const auto balance = state.balance;
    state = applyDelivery(state, 1, 30, kMaxLevel).value();
    QCOMPARE(state.maxUnlockedLevel, 1005);  // replaying never lowers progress
    QCOMPARE(state.balance, balance + 30);

    state.maxUnlockedLevel = 1000000;
    state = applyDelivery(state, 1000000, 30, kMaxLevel).value();
    QCOMPARE(state.maxUnlockedLevel, 1000001);
    state.maxUnlockedLevel = kMaxLevel - 1;
    state = applyDelivery(state, kMaxLevel - 1, 30, kMaxLevel).value();
    QCOMPARE(state.maxUnlockedLevel, kMaxLevel);
    QVERIFY(!state.finalLevelCompleted);
    state = applyDelivery(state, kMaxLevel, 30, kMaxLevel).value();
    QCOMPARE(state.maxUnlockedLevel, kMaxLevel);
    QVERIFY(state.finalLevelCompleted);
    state = applyDelivery(state, kMaxLevel, 30, kMaxLevel).value();
    QCOMPARE(state.maxUnlockedLevel, kMaxLevel);

    state = applyDelivery(newProgress(), 3, 30, 0).value();
    QCOMPARE(state.maxUnlockedLevel, 4);
    state = applyDelivery(state, 5, 30, 0).value();
    QCOMPARE(state.maxUnlockedLevel, 6);

    state.balance = 2147483640LL;
    state = applyDelivery(state, 71582789, 30, kMaxLevel).value();
    QCOMPARE(state.balance, 2147483670LL);
    QCOMPARE(state.maxUnlockedLevel, 71582790);

    state.balance = std::numeric_limits<std::int64_t>::max() - 30;
    state = applyDelivery(state, 71582790, 30, kMaxLevel).value();
    QCOMPARE(state.balance, std::numeric_limits<std::int64_t>::max());
    QVERIFY(!applyDelivery(state, 71582791, 30, kMaxLevel));
}

QTEST_APPLESS_MAIN(CoreRulesTest)

#include "test_core.moc"
