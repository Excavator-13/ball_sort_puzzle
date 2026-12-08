#include "core/Board.h"
#include "core/Levels.h"
#include "core/Progress.h"

#include <QtTest>

#include <set>

using namespace fireworks;

namespace {

Puzzle makeBoardPuzzle(std::vector<std::string> patterns,
                       OrderType type = OrderType::Normal, int baseReward = 30,
                       int tip = 10) {
    Puzzle puzzle;
    puzzle.type = type;
    puzzle.baseReward = baseReward;
    puzzle.preferenceTip = tip;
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
    void preferenceStatusRecoversAfterUndo();
    void deliveryRequiresSolvedAndPaysOnce();
    void levelThreeOrdersShareTheSameBoard();
    void levelCatalogIsValid();
    void progressDefaultsAndPurchases();
    void deliveryUnlocksLevelsAndCaps();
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
    QCOMPARE(session.preferenceStatus(), PreferenceStatus::NotApplicable);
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
    QCOMPARE(delivery->tip, 0);
    QCOMPARE(delivery->total, 30);
}

void CoreRulesTest::referenceLevelThreePreference() {
    const std::optional<Puzzle> puzzle = makePuzzle(3, OrderType::Preference);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle);
    QVERIFY(replayRoute(session, referenceRoute(3, OrderType::Preference)));
    QVERIFY(session.isSolved());
    expectColors(session.completionOrder(),
                 {Color::Red, Color::Green, Color::Yellow, Color::Blue});
    QCOMPARE(session.preferenceStatus(), PreferenceStatus::Met);
    QVERIFY(session.preferenceMet());
    const std::optional<DeliveryResult> delivery = session.deliver();
    QVERIFY(delivery.has_value());
    QCOMPARE(delivery->baseReward, 30);
    QCOMPARE(delivery->tip, 10);
    QCOMPARE(delivery->total, 40);
}

void CoreRulesTest::referenceLevelThreeNormalConflicts() {
    const std::optional<Puzzle> puzzle = makePuzzle(3, OrderType::Preference);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle);

    const std::vector<std::string> route = referenceRoute(3, OrderType::Normal);
    QVERIFY(replayRoute(session, std::vector<std::string>(route.begin(), route.begin() + 10)));
    expectColors(session.completionOrder(), {Color::Red, Color::Blue});
    QCOMPARE(session.preferenceStatus(), PreferenceStatus::Conflict);

    QVERIFY(replayRoute(session, std::vector<std::string>(route.begin() + 10, route.end())));
    QVERIFY(session.isSolved());
    expectColors(session.completionOrder(),
                 {Color::Red, Color::Blue, Color::Green, Color::Yellow});
    QCOMPARE(session.preferenceStatus(), PreferenceStatus::Conflict);
    const std::optional<DeliveryResult> delivery = session.deliver();
    QVERIFY(delivery.has_value());
    QCOMPARE(delivery->tip, 0);
    QCOMPARE(delivery->total, 30);
}

void CoreRulesTest::preferenceStatusRecoversAfterUndo() {
    const std::optional<Puzzle> puzzle = makePuzzle(3, OrderType::Preference);
    QVERIFY(puzzle.has_value());
    SortingSession session(*puzzle);
    const std::vector<std::string> route = referenceRoute(3, OrderType::Normal);

    QVERIFY(replayRoute(session, std::vector<std::string>(route.begin(), route.begin() + 10)));
    QCOMPARE(session.preferenceStatus(), PreferenceStatus::Conflict);

    QVERIFY(session.undo());  // undo the move that completed blue
    expectColors(session.completionOrder(), {Color::Red});
    QCOMPARE(session.preferenceStatus(), PreferenceStatus::Pending);
    QVERIFY(!session.isSolved());

    QVERIFY(clickMove(session, 2, 4));  // C -> E completes blue again
    expectColors(session.completionOrder(), {Color::Red, Color::Blue});
    QCOMPARE(session.preferenceStatus(), PreferenceStatus::Conflict);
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
    QCOMPARE(first->total, 30);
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
    QCOMPARE(preference->preferenceTip, 10);
    QCOMPARE(normal->preferenceTip, 0);
    QVERIFY(!normal->hasPreference());
    QVERIFY(preference->hasPreference());
}

void CoreRulesTest::levelCatalogIsValid() {
    QCOMPARE(levelCount(), 3);
    for (const LevelDefinition& level : levelDefinitions()) {
        QVERIFY(level.index >= 1);
        QCOMPARE(static_cast<int>(level.tubePatterns.size()), level.index <= 2 ? level.index + 2 : 6);
        QCOMPARE(level.baseReward, 30);
        const std::optional<Puzzle> normal = makePuzzle(level.index, OrderType::Normal);
        QVERIFY(normal.has_value());
        if (!level.offersPreference) {
            QVERIFY(!makePuzzle(level.index, OrderType::Preference).has_value());
        } else {
            QVERIFY(makePuzzle(level.index, OrderType::Preference).has_value());
        }
    }
    QVERIFY(!makePuzzle(4, OrderType::Normal).has_value());
    QVERIFY(!makePuzzle(0, OrderType::Normal).has_value());
    QVERIFY(!parseTubePattern("RRRRR").has_value());
    QVERIFY(!parseTubePattern("RX").has_value());
    QVERIFY(parseTubePattern("-")->empty());
}

void CoreRulesTest::progressDefaultsAndPurchases() {
    ProgressState state = newProgress();
    QCOMPARE(state.balance, 0);
    QCOMPARE(state.maxUnlockedLevel, 1);
    QVERIFY(state.ownedItems.empty());

    QCOMPARE(evaluatePurchase(state, kLampItemId).error, PurchaseError::InsufficientFunds);
    QCOMPARE(evaluatePurchase(state, "missing").error, PurchaseError::UnknownItem);

    state.balance = 30;
    const PurchaseEvaluation lamp = evaluatePurchase(state, kLampItemId);
    QVERIFY(lamp.ok());
    QCOMPARE(lamp.candidate.balance, 0);
    QVERIFY(ownsLamp(lamp.candidate));
    QVERIFY(!ownsStar(lamp.candidate));
    QCOMPARE(state.balance, 30);  // pure evaluation

    const PurchaseEvaluation again = evaluatePurchase(lamp.candidate, kLampItemId);
    QCOMPARE(again.error, PurchaseError::AlreadyOwned);
    const PurchaseEvaluation star = evaluatePurchase(lamp.candidate, kStarItemId);
    QCOMPARE(star.error, PurchaseError::InsufficientFunds);
}

void CoreRulesTest::deliveryUnlocksLevelsAndCaps() {
    ProgressState state = newProgress();
    state = applyDelivery(state, 1, 30, 3);
    QCOMPARE(state.balance, 30);
    QCOMPARE(state.maxUnlockedLevel, 2);
    state = applyDelivery(state, 2, 30, 3);
    QCOMPARE(state.balance, 60);
    QCOMPARE(state.maxUnlockedLevel, 3);

    const PurchaseEvaluation lamp = evaluatePurchase(state, kLampItemId);
    QVERIFY(lamp.ok());
    const PurchaseEvaluation star = evaluatePurchase(lamp.candidate, kStarItemId);
    QVERIFY(star.ok());
    QCOMPARE(star.candidate.balance, 0);

    state = applyDelivery(state, 3, 40, 3);
    QCOMPARE(state.balance, 100);
    QCOMPARE(state.maxUnlockedLevel, 3);
    state = applyDelivery(state, 3, 40, 3);
    QCOMPARE(state.balance, 140);
    QCOMPARE(state.maxUnlockedLevel, 3);
}

QTEST_APPLESS_MAIN(CoreRulesTest)

#include "test_core.moc"
