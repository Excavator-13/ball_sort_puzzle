#include "core/Levels.h"
#include "persistence/SaveStore.h"
#include "ui/FireworksPainter.h"
#include "ui/FireworksWidget.h"
#include "ui/MainWindow.h"
#include "ui/OrderDeskPage.h"
#include "ui/SettlementPage.h"
#include "ui/ShopPage.h"
#include "ui/SortingBoardWidget.h"
#include "ui/SortingPage.h"
#include "ui/Theme.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>
#include <functional>

using namespace fireworks;
using namespace ui;

namespace {

class FakeClock {
public:
    ChallengeClock::NowFn function() {
        return [this]() { return nowMs; };
    }
    void advance(long long ms) { nowMs += ms; }
    long long nowMs = 0;
};

QString screenshotDirectory() {
    return qEnvironmentVariable("FIREWORKS_SCREENSHOTS");
}

void saveScreenshot(QWidget* widget, const QString& name) {
    const QString directory = screenshotDirectory();
    if (directory.isEmpty()) {
        return;
    }
    QDir().mkpath(directory);
    const QString path = directory + QLatin1Char('/') + name + QStringLiteral(".png");
    if (!widget->grab().save(path)) {
        qWarning("Could not save screenshot %s", qPrintable(path));
    }
}

QPushButton* findButton(MainWindow& window, const char* objectName) {
    return window.findChild<QPushButton*>(QString::fromLatin1(objectName));
}

QString labelText(MainWindow& window, const char* objectName) {
    QLabel* label = window.findChild<QLabel*>(QString::fromLatin1(objectName));
    return label != nullptr ? label->text() : QString();
}

QWidget* findWidget(MainWindow& window, const char* objectName) {
    return window.findChild<QWidget*>(QString::fromLatin1(objectName));
}

bool isVisible(MainWindow& window, const char* objectName) {
    QWidget* widget = findWidget(window, objectName);
    return widget != nullptr && widget->isVisible();
}

void clickButton(MainWindow& window, const char* objectName) {
    QPushButton* button = findButton(window, objectName);
    QVERIFY2(button != nullptr, objectName);
    QVERIFY2(button->isEnabled(), objectName);
    QTest::mouseClick(button, Qt::LeftButton);
    QTest::qWait(40);
}

void clickButtonInstantly(MainWindow& window, const char* objectName) {
    QPushButton* button = findButton(window, objectName);
    QVERIFY2(button != nullptr, objectName);
    QMetaObject::invokeMethod(button, "click");
}

void clickTube(MainWindow& window, int index) {
    SortingBoardWidget* board = window.sortingPage()->board();
    QVERIFY(board != nullptr);
    QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier,
                      board->tubeCenter(index));
    QTest::qWait(30);
}

void replayViaUi(MainWindow& window, const std::vector<std::string>& route,
                 int pauseMs = 40) {
    for (const std::string& move : route) {
        const int from = move[0] - 'A';
        const int to = move[1] - 'A';
        clickTube(window, from);
        clickTube(window, to);
        QTest::qWait(pauseMs);
    }
    QTest::qWait(500);
}

void setChallenge(MainWindow& window, const char* objectName, bool checked) {
    auto* box = window.findChild<QCheckBox*>(QString::fromLatin1(objectName));
    QVERIFY2(box != nullptr, objectName);
    box->setChecked(checked);
    QTest::qWait(40);
}

void chooseShape(QComboBox* combo, FireworkShape shape) {
    const int index = combo->findData(static_cast<int>(shape));
    QVERIFY(index >= 0);
    combo->showPopup();
    combo->view()->setCurrentIndex(combo->model()->index(index, 0));
    QTest::keyClick(combo->view(), Qt::Key_Return);
    QCOMPARE(combo->currentIndex(), index);
}

void solveLevelOne(MainWindow& window) {
    clickTube(window, 1);
    clickTube(window, 0);
    QTest::qWait(700);
    clickTube(window, 2);
    clickTube(window, 1);
    QTest::qWait(700);
    QVERIFY(window.session() != nullptr);
    QVERIFY(window.session()->isSolved());
}

void seedSave(const QString& path, const ProgressState& state,
              std::optional<RunSnapshot> run = std::nullopt) {
    SaveStore store(path);
    QVERIFY2(store.save(SaveData{state, run}), "could not seed save file");
}

ProgressState gearedProgress(int level = 1) {
    ProgressState state = newProgress();
    state.balance = 200;
    state.maxUnlockedLevel = level;
    state.ownedItems = {kLampItemId, kWoodItemId, kStarItemId, kTextItemId,
                        kWrapperItemId, kLakeItemId};
    state.equippedItems = state.ownedItems;
    state.customText = "烟花";
    return state;
}

bool boardHasPixel(SortingBoardWidget* board,
                   const std::function<bool(const QColor&)>& predicate) {
    const QImage frame = board->grab().toImage();
    for (int y = 0; y < frame.height(); ++y) {
        for (int x = 0; x < frame.width(); ++x) {
            if (predicate(frame.pixelColor(x, y))) {
                return true;
            }
        }
    }
    return false;
}

bool hasCompletionRing(SortingBoardWidget* board, int tubeIndex, Color color) {
    const QPoint center = board->tubeCenter(tubeIndex);
    const QImage frame = board->grab(QRect(center.x() - 100, center.y() - 80, 25, 160))
                             .toImage();
    for (int y = 0; y < frame.height(); ++y) {
        for (int x = 0; x < frame.width(); ++x) {
            const QColor pixel = frame.pixelColor(x, y);
            const int primary = color == Color::Red ? pixel.red() : pixel.blue();
            const int opposite = color == Color::Red ? pixel.blue() : pixel.red();
            if (primary > 84 && primary > pixel.green() + 32 && primary > opposite + 32) {
                return true;
            }
        }
    }
    return false;
}

}  // namespace

class UiWalkthroughTest : public QObject {
    Q_OBJECT

private slots:
    void startupOpensWorkbenchWithLevelOne();
    void historyListsThreeFixedLevels();
    void legacyV2HistoryResumesSavedChallenges_data();
    void legacyV2HistoryResumesSavedChallenges();
    void switchOrderNeedsConfirmation();
    void historyReturnsToOriginalPage();
    void abandonNeedsConfirmation();
    void timedChallengeCountsPausesAndStops();
    void timedOutKeepsBaseReward();
    void levelThreeDoubleChallengePaysTips();
    void levelThreeConflictAndTimeoutUpdateBeforeDelivery();
    void perTubeShapesAreUsedByTheShow();
    void undoingAFireworkRemovesOnlyItsShapeConfig();
    void sixTubeShapeSelectorsKeepBoardGeometry_data();
    void sixTubeShapeSelectorsKeepBoardGeometry();
    void deliverySaveFailureRetriesOnce();
    void purchaseSaveFailureRetriesOnce();
    void shopEconomyLampAndPersistence();
    void customTextValidationAndCrossRunUse();
    void equipmentChangesApplyAndRevert();
    void fireworksGeometryStaysInBounds();
    void rapidMovesKeepCompletionFeedback();
    void resumeAfterRestartRestoresRun();
    void autoSaveFailureCanRetry();
    void legacyV1SaveMigratesToWorkbench();
    void restartUnlocksChallengeSelection();
    void shopPreviewsAreFreeAndTrialsDoNotEquip();
    void showClearsCanvasAfterDeliveryAndReplay_data();
    void showClearsCanvasAfterDeliveryAndReplay();
    void lakesideShowUsesDefaultStarAndWrappedColour();
    void timeLimitsLeaveHeadroomForReferenceRoutes();
    void walksThroughAllThreeLevels();
    void thirdLevelNeverOpensAFourth();
};

void UiWalkthroughTest::startupOpensWorkbenchWithLevelOne() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow window(std::make_unique<SaveStore>(dir.filePath(QStringLiteral("progress.json"))));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);

    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(window.progress().balance, 0);
    QVERIFY(window.session() != nullptr);
    QCOMPARE(window.session()->puzzle().level, 1);
    QVERIFY(window.hasUnfinishedRun());
    QVERIFY(!window.session()->challenges().timed);
    QVERIFY(!window.session()->challengesLocked());
    QCOMPARE(labelText(window, "sortingBalance"), QStringLiteral("¥0"));
    QVERIFY(!isVisible(window, "sortingTimerLabel"));
    QVERIFY(isVisible(window, "timedChallengeCheck"));
    QVERIFY(findWidget(window, "orderChallengeCheck") != nullptr);
    QVERIFY(findButton(window, "historyButton") != nullptr);
    QVERIFY(findButton(window, "sortingShopButton") != nullptr);
    QVERIFY(!findButton(window, "deliverButton")->isEnabled());
    QVERIFY(findButton(window, "undoButton") != nullptr);
    QVERIFY(!findButton(window, "undoButton")->isEnabled());

    saveScreenshot(&window, QStringLiteral("01-workbench-new-save"));
}

void UiWalkthroughTest::historyListsThreeFixedLevels() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.maxUnlockedLevel = 3;
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);
    // With all three levels open the workbench resumes the highest one.
    QCOMPARE(window.session()->puzzle().level, 3);

    clickButton(window, "historyButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    QCOMPARE(labelText(window, "levelStatus1"), QStringLiteral("已通关 · 可重玩"));
    QCOMPARE(labelText(window, "levelStatus2"), QStringLiteral("已通关 · 可重玩"));
    QCOMPARE(labelText(window, "levelStatus3"), QStringLiteral("已开放"));
    for (const char* name : {"acceptLevel1", "acceptLevel2", "acceptLevel3"}) {
        auto* accept = findButton(window, name);
        QVERIFY(accept != nullptr);
        QCOMPARE(accept->parentWidget()->findChildren<QPushButton*>().size(), 1);
    }
    QCOMPARE(findButton(window, "acceptLevel3")->text(), QStringLiteral("继续本关"));
    QVERIFY(findButton(window, "acceptLevel3Preference") == nullptr);
    QVERIFY(findButton(window, "acceptLevel4") == nullptr);
    saveScreenshot(&window, QStringLiteral("02-order-history"));

    clickButton(window, "acceptLevel3");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(window.session()->puzzle().level, 3);
    QVERIFY(findWidget(window, "orderBadge") == nullptr);
}

void UiWalkthroughTest::legacyV2HistoryResumesSavedChallenges_data() {
    QTest::addColumn<QString>("legacyType");
    QTest::addColumn<bool>("ordered");
    QTest::newRow("normal with order challenge") << QStringLiteral("normal") << true;
    QTest::newRow("preference without order challenge") << QStringLiteral("preference") << false;
}

void UiWalkthroughTest::legacyV2HistoryResumesSavedChallenges() {
    QFETCH(QString, legacyType);
    QFETCH(bool, ordered);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray fixture = QStringLiteral(R"({
        "version": 2,
        "progress": {"balance": 0, "maxUnlockedLevel": 3, "ownedItems": [], "equippedItems": []},
        "run": {"level": 3, "type": "%1", "elapsedMs": 4200, "locked": true,
                "challenges": {"timed": true, "ordered": %2},
                "moves": [[0,4], [0,5], [1,0]]}
    })").arg(legacyType, ordered ? QStringLiteral("true") : QStringLiteral("false")).toUtf8();
    QCOMPARE(file.write(fixture), fixture.size());
    file.close();

    FakeClock clock;
    MainWindow window(std::make_unique<SaveStore>(path), clock.function());
    window.show();
    auto* session = window.session();
    const std::vector<MoveRecord> moves{{0, 4}, {0, 5}, {1, 0}};
    QCOMPARE(session->puzzle().level, 3);
    QCOMPARE(session->moves(), moves);
    QCOMPARE(session->elapsedMs(), 4200);
    QVERIFY(session->challenges().timed);
    QCOMPARE(session->challenges().ordered, ordered);
    QVERIFY(session->challengesLocked());
    QVERIFY(session->canUndo());
    QVERIFY(!findWidget(window, "timedChallengeCheck")->isEnabled());
    QVERIFY(labelText(window, "sortingTitle").contains(levelTitle(3)));
    const BoardState beforeHistory = session->state();
    clickButton(window, "historyButton");
    clickButton(window, "acceptLevel3");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QVERIFY(!isVisible(window, "switchPrompt"));
    QCOMPARE(window.session(), session);
    QCOMPARE(session->state(), beforeHistory);
    QCOMPARE(session->elapsedMs(), 4200);

    clickButton(window, "undoButton");
    QCOMPARE(session->moves(), (std::vector<MoveRecord>{{0, 4}, {0, 5}}));
    const auto& route = referenceRoute(3, OrderType::Preference);
    replayViaUi(window, {route.begin() + 2, route.end()}, 0);
    QVERIFY(session->isSolved());
    clickButton(window, "deliverButton");
    QCOMPARE(labelText(window, "settlementTimingLabel"), QStringLiteral("+¥10"));
    QCOMPARE(labelText(window, "settlementTipLabel"),
             ordered ? QStringLiteral("+¥10") : QStringLiteral("未选挑战"));
    QCOMPARE(window.progress().balance, ordered ? 50 : 40);
}

void UiWalkthroughTest::switchOrderNeedsConfirmation() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.maxUnlockedLevel = 3;
    seeded.balance = 50;
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);
    QCOMPARE(window.session()->puzzle().level, 3);
    replayViaUi(window, {referenceRoute(3, OrderType::Normal).front()});
    QCOMPARE(window.session()->moves().size(), std::size_t(1));

    clickButton(window, "historyButton");
    clickButton(window, "acceptLevel2");
    QVERIFY(isVisible(window, "switchPrompt"));
    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    const QString prompt = labelText(window, "switchPromptLabel");
    QVERIFY(prompt.contains(QStringLiteral("第 2 关")));
    clickButton(window, "shopButton");
    clickButton(window, "buyLampButton");
    clickButton(window, "shopBackButton");
    QVERIFY(isVisible(window, "switchPrompt"));
    QCOMPARE(labelText(window, "switchPromptLabel"), prompt);
    QCOMPARE(labelText(window, "deskBalanceLabel"), money(20));
    clickButton(window, "cancelSwitchButton");
    QVERIFY(!isVisible(window, "switchPrompt"));
    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    QVERIFY(labelText(window, "deskMessage").contains(QStringLiteral("已取消")));
    QCOMPARE(window.session()->puzzle().level, 3);
    QCOMPARE(window.session()->moves().size(), std::size_t(1));

    clickButton(window, "acceptLevel2");
    clickButton(window, "shopButton");
    clickButton(window, "shopBackButton");
    QVERIFY(isVisible(window, "switchPrompt"));
    QCOMPARE(labelText(window, "switchPromptLabel"), prompt);
    clickButton(window, "confirmSwitchButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(window.session()->puzzle().level, 2);
    QCOMPARE(window.session()->puzzle().type, OrderType::Normal);
    QVERIFY(window.session()->moves().empty());
    saveScreenshot(&window, QStringLiteral("03-switch-confirmed"));
}

void UiWalkthroughTest::historyReturnsToOriginalPage() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    seedSave(path, gearedProgress(3));
    MainWindow window(std::make_unique<SaveStore>(path));
    window.show();
    clickButton(window, "historyButton");
    clickButton(window, "acceptLevel1");
    clickButton(window, "confirmSwitchButton");
    clickTube(window, 1);
    clickTube(window, 0);
    const BoardState board = window.session()->state();
    clickButton(window, "historyButton");
    QVERIFY(findButton(window, "deskBackButton")->text().contains(QStringLiteral("工作台")));
    clickButton(window, "deskBackButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(window.session()->puzzle().level, 1);
    QCOMPARE(window.session()->state(), board);
    clickTube(window, 2);
    clickTube(window, 1);
    QVERIFY(window.session()->isSolved());
    clickButton(window, "deliverButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, 230);
    QCOMPARE(window.progress().maxUnlockedLevel, 3);

    auto* canvas = window.settlementPage()->fireworks();
    const auto* delivered = window.session();
    const ShowArrangement original = window.settlementPage()->arrangement();
    QVERIFY(canvas->isPlaying());
    clickButton(window, "settlementDeskButton");
    QVERIFY(findButton(window, "deskBackButton")->text().contains(QStringLiteral("结算")));
    QVERIFY(!canvas->isPlaying());
    clickButton(window, "shopButton");
    clickButton(window, "shopBackButton");
    clickButton(window, "deskBackButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.session(), delivered);
    QVERIFY(!window.hasUnfinishedRun());
    QVERIFY(!SaveStore(path).load().run);
    QCOMPARE(labelText(window, "settlementOrderLabel"),
             QStringLiteral("第 1 关 · %1").arg(levelTitle(1)));
    QCOMPARE(labelText(window, "settlementBaseLabel"), QStringLiteral("¥30"));
    QCOMPARE(labelText(window, "settlementBalanceLabel"), QStringLiteral("¥230"));
    QVERIFY(!canvas->isPlaying());
    QVERIFY(canvas->lakeside());

    QSignalSpy started(canvas, &FireworksWidget::burstStarted);
    clickButton(window, "settlementReplayButton");
    QCOMPARE(started.count(), 1);
    QCOMPARE(started.first().first().toInt(), 0);
    QVERIFY(canvas->isPlaying());
    const ShowArrangement& replay = canvas->arrangement();
    QCOMPARE(replay.lakeside, original.lakeside);
    QCOMPARE(replay.shots.size(), original.shots.size());
    for (std::size_t i = 0; i < original.shots.size(); ++i) {
        QCOMPARE(replay.shots[i].color, original.shots[i].color);
        QCOMPARE(replay.shots[i].shape, original.shots[i].shape);
        QCOMPARE(replay.shots[i].text, original.shots[i].text);
        QCOMPARE(replay.shots[i].x, original.shots[i].x);
        QCOMPARE(replay.shots[i].y, original.shots[i].y);
    }
    QCOMPARE(window.progress().balance, 230);
}

void UiWalkthroughTest::abandonNeedsConfirmation() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);

    clickTube(window, 1);
    clickTube(window, 0);
    QTest::qWait(700);
    QCOMPARE(static_cast<int>(window.session()->completionOrder().size()), 1);

    clickButton(window, "abandonButton");
    QVERIFY(isVisible(window, "abandonPrompt"));
    clickButton(window, "abandonCancelButton");
    QVERIFY(!isVisible(window, "abandonPrompt"));
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(static_cast<int>(window.session()->completionOrder().size()), 1);

    clickButton(window, "abandonButton");
    clickButton(window, "abandonConfirmButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    QVERIFY(!window.hasUnfinishedRun());
    QCOMPARE(window.progress().balance, 0);
    QCOMPARE(window.progress().maxUnlockedLevel, 1);
    QVERIFY(labelText(window, "deskMessage").contains(QStringLiteral("已放弃")));

    clickButton(window, "acceptLevel1");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(window.session()->moveCount(), 0);
    QVERIFY(window.session()->completionOrder().empty());
    QCOMPARE(static_cast<int>(window.session()->tubes()[0].size()), 3);
    saveScreenshot(&window, QStringLiteral("04-abandon-restarted"));
}

void UiWalkthroughTest::timedChallengeCountsPausesAndStops() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    FakeClock clock;
    MainWindow window(std::make_unique<SaveStore>(path), clock.function());
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);

    setChallenge(window, "timedChallengeCheck", true);
    QCOMPARE(window.session()->timeLimitSeconds(), 30);
    QVERIFY(window.session()->challenges().timed);

    clickTube(window, 1);  // first valid pick locks + starts
    QVERIFY(window.session()->challengesLocked());
    QVERIFY(!window.findChild<QCheckBox*>(QStringLiteral("timedChallengeCheck"))
                 ->isEnabled());

    clock.advance(5000);
    QTest::qWait(320);
    QVERIFY(labelText(window, "sortingTimerLabel").contains(QStringLiteral("5 / 30")));

    clickButton(window, "sortingShopButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("shopPage"));
    QVERIFY(!window.session()->timerRunning());
    clock.advance(10000);  // shopping is free time
    clickButton(window, "shopBackButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QVERIFY(window.session()->timerRunning());
    clock.advance(2000);
    QTest::qWait(320);
    QVERIFY(labelText(window, "sortingTimerLabel").contains(QStringLiteral("7 / 30")));

    clickTube(window, 0);  // finish the red firework
    QTest::qWait(700);
    QVERIFY(window.session()->canUndo());
    clock.advance(1000);
    QTest::qWait(220);
    clickButton(window, "undoButton");
    QCOMPARE(window.session()->elapsedMs(), 8000);  // undo never refunds time

    clickTube(window, 1);
    clickTube(window, 0);
    QTest::qWait(700);
    clock.advance(1000);  // 9 seconds when the last firework finishes
    clickTube(window, 2);
    clickTube(window, 1);
    QTest::qWait(700);
    QVERIFY(window.session()->isSolved());
    QVERIFY(!window.session()->timerRunning());
    const long long finalElapsed = window.session()->elapsedMs();
    clock.advance(9000);
    QTest::qWait(250);
    QCOMPARE(window.session()->elapsedMs(), finalElapsed);
    QCOMPARE(labelText(window, "sortingTimerLabel"),
             QStringLiteral("已达成 · 小费 +¥10"));
    clickButton(window, "undoButton");
    QVERIFY(window.session()->timerRunning());
    QVERIFY(labelText(window, "sortingTimerLabel").contains(QStringLiteral("计时")));
    clickTube(window, 2);
    clickTube(window, 1);
    QVERIFY(window.session()->isSolved());
    QCOMPARE(labelText(window, "sortingTimerLabel"),
             QStringLiteral("已达成 · 小费 +¥10"));

    clickButton(window, "deliverButton");
    QTest::qWait(300);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, 40);
    QCOMPARE(labelText(window, "settlementBaseLabel"), QStringLiteral("¥30"));
    QCOMPARE(labelText(window, "settlementTimingLabel"), QStringLiteral("+¥10"));
    QCOMPARE(labelText(window, "settlementBalanceLabel"), QStringLiteral("¥40"));
    saveScreenshot(&window, QStringLiteral("05-timed-settlement"));

    const SaveLoadResult saved = SaveStore(path).load();
    QVERIFY(saved.ok);
    QVERIFY(!saved.run.has_value());
    QCOMPARE(saved.state.balance, 40);
}

void UiWalkthroughTest::timedOutKeepsBaseReward() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    FakeClock clock;
    MainWindow window(
        std::make_unique<SaveStore>(dir.filePath(QStringLiteral("progress.json"))),
        clock.function());
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);

    setChallenge(window, "timedChallengeCheck", true);
    clickTube(window, 1);
    clock.advance(31000);  // one second past the level-1 limit
    QTest::qWait(320);
    QVERIFY(window.session()->timedOut());
    QVERIFY(isVisible(window, "sortingTimerLabel"));
    QCOMPARE(labelText(window, "sortingTimerLabel"), QStringLiteral("已超时"));
    saveScreenshot(&window, QStringLiteral("06-timed-out"));

    clickTube(window, 0);
    QTest::qWait(700);
    clickTube(window, 2);
    clickTube(window, 1);
    QTest::qWait(700);
    QVERIFY(window.session()->isSolved());
    clickButton(window, "deliverButton");
    QTest::qWait(300);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, 30);
    QCOMPARE(labelText(window, "settlementTimingLabel"), QStringLiteral("未达成"));
}

void UiWalkthroughTest::levelThreeDoubleChallengePaysTips() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.maxUnlockedLevel = 3;
    seedSave(path, seeded);

    FakeClock clock;
    MainWindow window(std::make_unique<SaveStore>(path), clock.function());
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);
    QCOMPARE(window.session()->puzzle().level, 3);

    setChallenge(window, "timedChallengeCheck", true);
    setChallenge(window, "orderChallengeCheck", true);
    QCOMPARE(window.session()->timeLimitSeconds(), 120);

    replayViaUi(window, referenceRoute(3, OrderType::Preference));
    QVERIFY(window.session()->isSolved());
    QCOMPARE(window.session()->orderChallengeStatus(), OrderChallengeStatus::Met);
    QCOMPARE(labelText(window, "preferenceStatusLabel"),
             QStringLiteral("已达成 · 小费 +¥10"));
    QCOMPARE(labelText(window, "sortingTimerLabel"),
             labelText(window, "preferenceStatusLabel"));
    auto* chips = window.findChild<QWidget*>(QStringLiteral("completionChips"));
    QVERIFY(chips && chips->isVisible());
    const QStringList names = {QStringLiteral("红色"), QStringLiteral("绿色"),
                               QStringLiteral("黄色"), QStringLiteral("蓝色")};
    for (int index = 0; index < names.size(); ++index) {
        const QLayoutItem* item = chips->layout()->itemAt(index * 2);
        QVERIFY(item && item->widget());
        QCOMPARE(item->widget()->accessibleName(),
                 QStringLiteral("%1烟花，第%2发").arg(names[index]).arg(index + 1));
    }
    saveScreenshot(&window, QStringLiteral("07-double-challenge-met"));

    clickButton(window, "undoButton");
    QVERIFY(labelText(window, "sortingTimerLabel").startsWith(QStringLiteral("计时")));
    QCOMPARE(labelText(window, "preferenceStatusLabel"), QStringLiteral("待达成"));
    QCOMPARE(window.progress().balance, 0);
    replayViaUi(window, {referenceRoute(3, OrderType::Preference).back()}, 0);
    QCOMPARE(labelText(window, "sortingTimerLabel"), QStringLiteral("已达成 · 小费 +¥10"));
    QCOMPARE(labelText(window, "preferenceStatusLabel"), QStringLiteral("已达成 · 小费 +¥10"));

    clickButton(window, "deliverButton");
    QTest::qWait(300);
    QCOMPARE(window.progress().balance, 50);
    QCOMPARE(labelText(window, "settlementBaseLabel"), QStringLiteral("¥30"));
    QCOMPARE(labelText(window, "settlementTimingLabel"), QStringLiteral("+¥10"));
    QCOMPARE(labelText(window, "settlementTipLabel"), QStringLiteral("+¥10"));
    QCOMPARE(labelText(window, "settlementBalanceLabel"), QStringLiteral("¥50"));
    saveScreenshot(&window, QStringLiteral("08-double-challenge-settlement"));
}

void UiWalkthroughTest::levelThreeConflictAndTimeoutUpdateBeforeDelivery() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.maxUnlockedLevel = 3;
    seedSave(path, seeded);
    FakeClock clock;
    MainWindow window(std::make_unique<SaveStore>(path), clock.function());
    window.show();
    setChallenge(window, "timedChallengeCheck", true);
    setChallenge(window, "orderChallengeCheck", true);
    const auto& route = referenceRoute(3, OrderType::Normal);
    replayViaUi(window, {route.begin(), route.begin() + 10}, 0);
    QCOMPARE(labelText(window, "preferenceStatusLabel"), QStringLiteral("顺序冲突"));
    clickButton(window, "undoButton");
    QCOMPARE(labelText(window, "preferenceStatusLabel"), QStringLiteral("待达成"));
    replayViaUi(window, {route.begin() + 9, route.end()}, 0);
    QVERIFY(window.session()->isSolved());
    QCOMPARE(labelText(window, "sortingTimerLabel"), QStringLiteral("已达成 · 小费 +¥10"));
    QCOMPARE(labelText(window, "preferenceStatusLabel"), QStringLiteral("顺序冲突"));
    clickButton(window, "undoButton");
    clock.advance(121000);
    QTRY_COMPARE(labelText(window, "sortingTimerLabel"), QStringLiteral("已超时"));
    replayViaUi(window, {route.back()}, 0);
    QCOMPARE(labelText(window, "sortingTimerLabel"), QStringLiteral("已超时"));
    QCOMPARE(labelText(window, "preferenceStatusLabel"), QStringLiteral("顺序冲突"));
    QCOMPARE(window.progress().balance, 0);
    clickButton(window, "deliverButton");
    QCOMPARE(window.progress().balance, 30);
}

void UiWalkthroughTest::perTubeShapesAreUsedByTheShow() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = gearedProgress(1);
    seeded.balance = 200;
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);
    auto* board = window.sortingPage()->board();
    const QRect initialBoard = board->geometry();
    const QPoint initialTube = board->tubeCenter(0);

    clickTube(window, 1);
    clickTube(window, 0);
    QTest::qWait(700);
    auto* combo0 = window.findChild<QComboBox*>(QStringLiteral("shapeCombo0"));
    QVERIFY(combo0 != nullptr);
    QVERIFY(combo0->isVisible());
    QCOMPARE(combo0->parentWidget(), board);
    QCOMPARE(combo0->geometry(), board->shapeSelectorRect(0));
    QCOMPARE(combo0->currentData().toInt(), static_cast<int>(FireworkShape::Star));
    QCOMPARE(combo0->count(), 3);
    QCOMPARE(combo0->itemData(0).toInt(), static_cast<int>(FireworkShape::Circle));
    QCOMPARE(combo0->itemData(1).toInt(), static_cast<int>(FireworkShape::Star));
    QCOMPARE(combo0->itemData(2).toInt(), static_cast<int>(FireworkShape::Text));
    QCOMPARE(window.session()->tubeShape(0), FireworkShape::Default);
    QCOMPARE(board->geometry(), initialBoard);
    QCOMPARE(board->tubeCenter(0), initialTube);
    QVERIFY(combo0->findData(static_cast<int>(FireworkShape::Text)) >= 0);
    chooseShape(combo0, FireworkShape::Star);
    QTest::qWait(60);

    clickTube(window, 2);
    clickTube(window, 1);
    QTest::qWait(700);
    auto* combo1 = window.findChild<QComboBox*>(QStringLiteral("shapeCombo1"));
    QVERIFY(combo1 != nullptr);
    QCOMPARE(board->geometry(), initialBoard);
    clickButton(window, "sortingShopButton");
    clickButton(window, "toggleStarButton");
    clickButton(window, "shopBackButton");
    combo0 = window.findChild<QComboBox*>(QStringLiteral("shapeCombo0"));
    combo1 = window.findChild<QComboBox*>(QStringLiteral("shapeCombo1"));
    QVERIFY(combo0 != nullptr && combo1 != nullptr);
    QCOMPARE(combo0->currentData().toInt(), static_cast<int>(FireworkShape::Star));
    QCOMPARE(combo1->currentData().toInt(), static_cast<int>(FireworkShape::Circle));
    QCOMPARE(window.session()->tubeShape(1), FireworkShape::Default);
    chooseShape(combo1, FireworkShape::Text);
    QTest::qWait(60);
    window.resize(1080, 740);
    QTest::qWait(100);
    QVERIFY(board->parentWidget()->rect().contains(board->geometry()));
    QCOMPARE(combo1->geometry(), board->shapeSelectorRect(1));
    QVERIFY(board->rect().contains(combo1->geometry()));
    saveScreenshot(&window, QStringLiteral("27-shape-selectors"));

    QCOMPARE(window.session()->tubeShape(0), FireworkShape::Star);
    QCOMPARE(window.session()->tubeShape(1), FireworkShape::Text);

    clickButton(window, "deliverButton");
    QTest::qWait(350);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, 230);

    const ShowArrangement& arrangement = window.settlementPage()->arrangement();
    QCOMPARE(static_cast<int>(arrangement.shots.size()), 2);
    QCOMPARE(arrangement.shots[0].color, Color::Red);
    QCOMPARE(arrangement.shots[0].shape, FireworkShape::Star);
    QCOMPARE(arrangement.shots[1].color, Color::Blue);
    QCOMPARE(arrangement.shots[1].shape, FireworkShape::Text);
    QCOMPARE(arrangement.shots[1].text, QStringLiteral("烟花"));
    QVERIFY(arrangement.shots[0].x >= 0.20 && arrangement.shots[0].x <= 0.80);
    QVERIFY(arrangement.shots[0].y >= 0.22 && arrangement.shots[0].y <= 0.62);
    saveScreenshot(&window, QStringLiteral("09-mixed-shapes-settlement"));

    // Repeated clicks on the workbench deliver button cannot pay again.
    clickButtonInstantly(window, "deliverButton");
    clickButtonInstantly(window, "deliverButton");
    QTest::qWait(100);
    QCOMPARE(window.progress().balance, 230);

    // Replaying keeps the arrangement and never touches the balance.
    const std::size_t shots = arrangement.shots.size();
    const qreal firstX = arrangement.shots.front().x;
    const qreal firstY = arrangement.shots.front().y;
    clickButton(window, "settlementReplayButton");
    QTest::qWait(100);
    QCOMPARE(window.progress().balance, 230);
    QCOMPARE(window.settlementPage()->arrangement().shots.size(), shots);
    QCOMPARE(window.settlementPage()->arrangement().shots.front().x, firstX);
    QCOMPARE(window.settlementPage()->arrangement().shots.front().y, firstY);
    QVERIFY(window.settlementPage()->fireworks()->isPlaying());
}

void UiWalkthroughTest::undoingAFireworkRemovesOnlyItsShapeConfig() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    seedSave(path, gearedProgress(1));

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);

    clickTube(window, 1);
    clickTube(window, 0);
    QTest::qWait(700);
    auto* redCombo = window.findChild<QComboBox*>(QStringLiteral("shapeCombo0"));
    QVERIFY(redCombo != nullptr);
    chooseShape(redCombo, FireworkShape::Star);
    QTest::qWait(60);

    clickTube(window, 2);
    clickTube(window, 1);
    QTest::qWait(700);
    auto* blueCombo = window.findChild<QComboBox*>(QStringLiteral("shapeCombo1"));
    QVERIFY(blueCombo != nullptr);
    chooseShape(blueCombo, FireworkShape::Text);
    QTest::qWait(60);
    QCOMPARE(static_cast<int>(window.session()->tubeShapes().size()), 2);

    clickButton(window, "undoButton");
    QTest::qWait(120);
    // The undone blue firework loses its override; the red one keeps its own.
    QVERIFY(window.findChild<QComboBox*>(QStringLiteral("shapeCombo1")) == nullptr);
    auto* remaining = window.findChild<QComboBox*>(QStringLiteral("shapeCombo0"));
    QVERIFY(remaining != nullptr);
    QCOMPARE(remaining->currentData().toInt(),
             static_cast<int>(FireworkShape::Star));
    QCOMPARE(window.session()->tubeShape(0), FireworkShape::Star);
    QCOMPARE(static_cast<int>(window.session()->tubeShapes().size()), 1);
    QVERIFY(!findButton(window, "deliverButton")->isEnabled());
}

void UiWalkthroughTest::sixTubeShapeSelectorsKeepBoardGeometry_data() {
    QTest::addColumn<bool>("minimumSize");
    QTest::newRow("default window") << false;
    QTest::newRow("minimum window") << true;
}

void UiWalkthroughTest::sixTubeShapeSelectorsKeepBoardGeometry() {
    QFETCH(bool, minimumSize);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    seedSave(path, gearedProgress(3));
    MainWindow window(std::make_unique<SaveStore>(path));
    if (minimumSize) {
        window.resize(window.minimumSize());
    }
    window.show();
    QTest::qWait(120);
    auto* board = window.sortingPage()->board();
    const QRect original = board->geometry();
    std::vector<QPoint> centers;
    for (int tube = 0; tube < 6; ++tube) {
        centers.push_back(board->tubeCenter(tube));
    }
    const auto verify = [&](int count) {
        QCOMPARE(board->geometry(), original);
        int visible = 0;
        for (int tube = 0; tube < 6; ++tube) {
            QCOMPARE(board->tubeCenter(tube), centers[tube]);
            auto* combo = board->findChild<QComboBox*>(QStringLiteral("shapeCombo%1").arg(tube));
            if (!combo) {
                continue;
            }
            QVERIFY(combo->isVisible());
            QCOMPARE(combo->geometry(), board->shapeSelectorRect(tube));
            QVERIFY(board->rect().contains(combo->geometry()));
            QVERIFY(combo->geometry().bottom() < centers[tube].y());
            QVERIFY(qAbs(combo->geometry().center().x() - centers[tube].x()) <= 1);
            ++visible;
        }
        QCOMPARE(visible, count);
    };
    verify(0);
    replayViaUi(window, referenceRoute(3, OrderType::Preference), 0);
    QTest::qWait(350);
    verify(4);
    clickButton(window, "undoButton");
    verify(3);
}

void UiWalkthroughTest::deliverySaveFailureRetriesOnce() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);
    solveLevelOne(window);

    window.saveStore()->setWriteFailureForTesting(true);
    clickButton(window, "deliverButton");
    QTest::qWait(150);
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(window.progress().balance, 0);
    QVERIFY(window.session()->delivered());
    const auto solvedMoves = window.session()->moves();
    QVERIFY(labelText(window, "sortingSaveError").contains(QStringLiteral("存档写入失败")));
    QVERIFY(findButton(window, "sortingRetryButton")->isVisible());
    saveScreenshot(&window, QStringLiteral("10-delivery-save-error"));

    for (const char* button : {"historyButton", "sortingShopButton"}) {
        QVERIFY(!findButton(window, button)->isEnabled());
        clickButtonInstantly(window, button);
        QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
        QVERIFY(window.session()->isSolved());
        QCOMPARE(window.session()->moves(), solvedMoves);
        QVERIFY(isVisible(window, "sortingRetryButton"));
    }
    const SaveLoadResult beforeRetry = SaveStore(path).load();
    QVERIFY(beforeRetry.ok);
    QCOMPARE(beforeRetry.state.balance, 0);
    QCOMPARE(beforeRetry.state.maxUnlockedLevel, 1);
    QVERIFY(beforeRetry.run.has_value());
    QCOMPARE(beforeRetry.run->moves, solvedMoves);

    clickButtonInstantly(window, "deliverButton");
    clickButtonInstantly(window, "deliverButton");
    QTest::qWait(100);
    QCOMPARE(window.progress().balance, 0);

    window.saveStore()->setWriteFailureForTesting(false);
    clickButton(window, "sortingRetryButton");
    QTest::qWait(350);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, 30);
    clickButtonInstantly(window, "sortingRetryButton");
    QCOMPARE(window.progress().balance, 30);

    const SaveLoadResult loaded = SaveStore(path).load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state.balance, 30);
    QCOMPARE(loaded.state.maxUnlockedLevel, 2);
    QVERIFY(!loaded.run.has_value());
}

void UiWalkthroughTest::purchaseSaveFailureRetriesOnce() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.balance = 100;
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);

    clickButton(window, "sortingShopButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("shopPage"));
    auto* shopScroll = window.findChild<QScrollArea*>(QStringLiteral("shopScroll"));
    QVERIFY(shopScroll != nullptr);
    auto* edit = window.findChild<QLineEdit*>(QStringLiteral("customTextEdit"));
    QVERIFY(edit != nullptr);
    // Exercise a scrolled viewport even on platforms where the full grid fits.
    shopScroll->setMaximumHeight(450);
    QTest::qWait(40);
    shopScroll->ensureWidgetVisible(findButton(window, "buyTextButton"));
    edit->setText(QStringLiteral("新年"));
    const auto cardRects = [&]() {
        std::vector<QRect> rects;
        for (int i = 0; i < shopScroll->widget()->layout()->count(); ++i) {
            const QWidget* card = shopScroll->widget()->layout()->itemAt(i)->widget();
            rects.emplace_back(card->mapTo(shopScroll->viewport(), QPoint()), card->size());
        }
        return rects;
    };
    const QRect scrollGeometry = shopScroll->geometry();
    const auto originalCards = cardRects();
    QCOMPARE(originalCards.size(), std::size_t(6));
    const int scrollPosition = shopScroll->verticalScrollBar()->value();
    QVERIFY(scrollPosition > 0);
    const auto verifyGrid = [&]() {
        QCOMPARE(shopScroll->geometry(), scrollGeometry);
        QCOMPARE(cardRects(), originalCards);
        QCOMPARE(shopScroll->verticalScrollBar()->value(), scrollPosition);
    };
    clickButton(window, "buyTextButton");
    QVERIFY(isVisible(window, "textPurchasePrompt"));
    QCOMPARE(window.progress().balance, 100);
    QVERIFY(!ownsItem(window.progress(), kTextItemId));
    verifyGrid();

    window.saveStore()->setWriteFailureForTesting(true);
    clickButton(window, "confirmTextPurchaseButton");
    QCOMPARE(window.progress().balance, 100);
    QVERIFY(!ownsItem(window.progress(), kTextItemId));
    QVERIFY(!isEquipped(window.progress(), kTextItemId));
    QVERIFY(labelText(window, "shopMessage").contains(QStringLiteral("购买未保存")));
    QVERIFY(findButton(window, "shopRetryButton")->isVisible());
    verifyGrid();

    clickButton(window, "shopRetryButton");
    QCOMPARE(window.progress().balance, 100);
    verifyGrid();

    window.saveStore()->setWriteFailureForTesting(false);
    clickButton(window, "shopRetryButton");
    QCOMPARE(window.progress().balance, 55);
    QVERIFY(ownsItem(window.progress(), kTextItemId));
    QVERIFY(isEquipped(window.progress(), kTextItemId));
    QVERIFY(!isVisible(window, "shopMessage"));
    QCOMPARE(labelText(window, "textStatusLabel"), QStringLiteral("已装备"));
    verifyGrid();

    const SaveLoadResult loaded = SaveStore(path).load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state.balance, 55);
    QVERIFY(isEquipped(loaded.state, kTextItemId));
    QVERIFY(loaded.run.has_value());
}

void UiWalkthroughTest::shopEconomyLampAndPersistence() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    {
        MainWindow window(std::make_unique<SaveStore>(path));
        window.resize(1180, 820);
        window.show();
        QTest::qWait(120);
        solveLevelOne(window);
        clickButton(window, "deliverButton");
        QTest::qWait(300);
        QCOMPARE(window.progress().balance, 30);

        clickButton(window, "settlementShopButton");
        QCOMPARE(window.currentPageName(), QStringLiteral("shopPage"));
        QCOMPARE(labelText(window, "shopBalanceLabel"), QStringLiteral("¥30"));
        QVERIFY(findButton(window, "buyLampButton")->isVisible());
        saveScreenshot(&window, QStringLiteral("11-shop-six-cards"));

        clickButton(window, "buyLampButton");
        QTest::qWait(150);
        QCOMPARE(window.progress().balance, 0);
        QVERIFY(isEquipped(window.progress(), kLampItemId));
        QCOMPARE(labelText(window, "lampStatusLabel"), QStringLiteral("已装备"));
        QVERIFY(labelText(window, "starStatusLabel").contains(QStringLiteral("余额不足")));
        QVERIFY(!findButton(window, "buyLampButton")->isEnabled());
        saveScreenshot(&window, QStringLiteral("12-shop-lamp-bought"));

        clickButton(window, "buyStarButton");
        QTest::qWait(100);
        QVERIFY(labelText(window, "shopMessage").contains(QStringLiteral("余额不足")));
        QCOMPARE(window.progress().balance, 0);

        clickButton(window, "toggleLampButton");
        QTest::qWait(100);
        QVERIFY(!isEquipped(window.progress(), kLampItemId));
        QCOMPARE(labelText(window, "lampStatusLabel"), QStringLiteral("已卸下"));
        clickButton(window, "toggleLampButton");
        QTest::qWait(100);
        QVERIFY(isEquipped(window.progress(), kLampItemId));

        clickButton(window, "shopBackButton");
        QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
        clickButton(window, "settlementNextButton");
        QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
        QCOMPARE(window.session()->puzzle().level, 2);
        QVERIFY(window.sortingPage()->board()->lampOwned());
        saveScreenshot(&window, QStringLiteral("13-level-two-with-lamp"));
    }

    MainWindow restored(std::make_unique<SaveStore>(path));
    restored.resize(1180, 820);
    restored.show();
    QTest::qWait(150);
    QVERIFY(ownsItem(restored.progress(), kLampItemId));
    QVERIFY(isEquipped(restored.progress(), kLampItemId));
    QCOMPARE(restored.progress().maxUnlockedLevel, 2);
    QCOMPARE(restored.session()->puzzle().level, 2);
    QVERIFY(restored.sortingPage()->board()->lampOwned());
    saveScreenshot(&restored, QStringLiteral("14-after-restart-lamp-restored"));
}

void UiWalkthroughTest::customTextValidationAndCrossRunUse() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.balance = 100;
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);

    clickButton(window, "sortingShopButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("shopPage"));
    auto* edit = window.findChild<QLineEdit*>(QStringLiteral("customTextEdit"));
    QVERIFY(edit != nullptr);

    clickButton(window, "buyTextButton");
    QTest::qWait(80);
    QVERIFY(labelText(window, "shopMessage").contains(QStringLiteral("1–6")));

    edit->setText(QStringLiteral("七彩烟花超长句"));
    clickButton(window, "buyTextButton");
    QTest::qWait(80);
    QVERIFY(labelText(window, "shopMessage").contains(QStringLiteral("最多 6")));
    QCOMPARE(window.progress().balance, 100);

    for (const char16_t codePoint : {u'\u2060', u'\u2800', u'\u3164', u'\uFFFF'}) {
        edit->setText(QString(QChar(codePoint)));
        clickButton(window, "buyTextButton");
        QVERIFY(!isVisible(window, "textPurchasePrompt"));
        QVERIFY(labelText(window, "shopMessage").contains(QStringLiteral("不可显示")));
        QCOMPARE(window.progress().balance, 100);
        QVERIFY(!ownsItem(window.progress(), kTextItemId));
    }

    edit->setText(QStringLiteral("新年"));
    clickButton(window, "previewTextButton");
    auto* preview = window.findChild<FireworksWidget*>(QStringLiteral("textPreviewWidget"));
    QVERIFY(preview != nullptr);
    QVERIFY(preview->isPlaying());
    QCOMPARE(preview->arrangement().shots.front().text, QStringLiteral("新年"));
    clickButton(window, "buyTextButton");
    QTest::qWait(80);
    QVERIFY(isVisible(window, "textPurchasePrompt"));
    saveScreenshot(&window, QStringLiteral("15-custom-text-confirm"));

    clickButton(window, "cancelTextPurchaseButton");
    QVERIFY(!isVisible(window, "textPurchasePrompt"));
    QCOMPARE(window.progress().balance, 100);
    QVERIFY(!ownsItem(window.progress(), kTextItemId));

    clickButton(window, "buyTextButton");
    QTest::qWait(60);
    clickButton(window, "confirmTextPurchaseButton");
    QTest::qWait(150);
    QCOMPARE(window.progress().balance, 55);
    QVERIFY(ownsItem(window.progress(), kTextItemId));
    QVERIFY(isEquipped(window.progress(), kTextItemId));
    QCOMPARE(QString::fromStdString(window.progress().customText), QStringLiteral("新年"));
    QVERIFY(!edit->isEnabled());
    QCOMPARE(edit->text(), QStringLiteral("新年"));
    saveScreenshot(&window, QStringLiteral("16-custom-text-bought"));

    clickButton(window, "shopBackButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    solveLevelOne(window);
    auto* combo0 = window.findChild<QComboBox*>(QStringLiteral("shapeCombo0"));
    QVERIFY(combo0 != nullptr);
    const int textIndex = combo0->findData(static_cast<int>(FireworkShape::Text));
    QVERIFY(textIndex >= 0);
    QCOMPARE(combo0->itemText(textIndex), QStringLiteral("文字 · 新年"));
    chooseShape(combo0, FireworkShape::Text);
    QTest::qWait(60);

    clickButton(window, "deliverButton");
    QTest::qWait(300);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    const ShowArrangement& arrangement = window.settlementPage()->arrangement();
    QCOMPARE(static_cast<int>(arrangement.shots.size()), 2);
    QCOMPARE(arrangement.shots[0].shape, FireworkShape::Text);
    QCOMPARE(arrangement.shots[0].text, QStringLiteral("新年"));
    QVERIFY(!buildTargets(arrangement.shots[0],
                          burstGeometry(arrangement.shots[0], QSizeF(700, 520), false))
                 .textPath.isEmpty());

    // Cross-run use: the purchased text survives the delivery and is offered
    // again on the next order.
    clickButton(window, "settlementNextButton");
    QCOMPARE(window.session()->puzzle().level, 2);
    replayViaUi(window, {"AD", "CD", "AC"});
    QVERIFY(window.session()->completionOrder().size() == 1);
    const int greenTube = window.session()->completedTubeFor(Color::Green);
    QVERIFY(greenTube >= 0);
    auto* greenCombo = window.findChild<QComboBox*>(
        QStringLiteral("shapeCombo%1").arg(greenTube));
    QVERIFY(greenCombo != nullptr);
    QVERIFY(greenCombo->findData(static_cast<int>(FireworkShape::Text)) >= 0);
    QCOMPARE(QString::fromStdString(window.progress().customText), QStringLiteral("新年"));
}

void UiWalkthroughTest::equipmentChangesApplyAndRevert() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    seedSave(path, gearedProgress(1));

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);

    SortingBoardWidget* board = window.sortingPage()->board();
    QVERIFY(board->lampOwned());
    QVERIFY(board->woodOwned());
    QVERIFY(board->redGoldWrapper());

    clickTube(window, 1);
    QVERIFY(window.session()->selected() == 1);
    // The legal-target highlight stays readable on the wood workbench.
    QVERIFY(boardHasPixel(board, [](const QColor& c) {
        return c.green() > 120 && c.green() > c.red() + 30 &&
               c.green() > c.blue() + 20;
    }));
    clickTube(window, 0);
    QTest::qWait(700);
    QVERIFY(window.session()->isTubeComplete(0));
    saveScreenshot(&window, QStringLiteral("17-wood-and-wrapped-firework"));

    clickButton(window, "sortingShopButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("shopPage"));
    clickButton(window, "toggleLampButton");
    clickButton(window, "toggleWoodButton");
    clickButton(window, "toggleWrapperButton");
    clickButton(window, "toggleLakeButton");
    clickButton(window, "toggleStarButton");
    clickButton(window, "toggleTextButton");
    QTest::qWait(120);
    QVERIFY(!isEquipped(window.progress(), kLampItemId));
    QVERIFY(!isEquipped(window.progress(), kWoodItemId));
    QVERIFY(!isEquipped(window.progress(), kWrapperItemId));
    QVERIFY(!isEquipped(window.progress(), kLakeItemId));
    QVERIFY(!isEquipped(window.progress(), kStarItemId));
    QVERIFY(!isEquipped(window.progress(), kTextItemId));
    for (const std::string& id : {kLampItemId, kWoodItemId, kWrapperItemId,
                                  kLakeItemId, kStarItemId, kTextItemId}) {
        QVERIFY(ownsItem(window.progress(), id));
    }

    clickButton(window, "shopBackButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QVERIFY(!board->lampOwned());
    QVERIFY(!board->woodOwned());
    QVERIFY(!board->redGoldWrapper());
    saveScreenshot(&window, QStringLiteral("18-equipment-removed"));

    // Re-equip everything; the appearance is owned, not lost.
    clickButton(window, "sortingShopButton");
    clickButton(window, "toggleLampButton");
    clickButton(window, "toggleWoodButton");
    clickButton(window, "toggleWrapperButton");
    clickButton(window, "toggleLakeButton");
    clickButton(window, "toggleStarButton");
    clickButton(window, "toggleTextButton");
    QTest::qWait(120);
    clickButton(window, "shopBackButton");
    QVERIFY(board->lampOwned());
    QVERIFY(board->woodOwned());
    QVERIFY(board->redGoldWrapper());
}

void UiWalkthroughTest::fireworksGeometryStaysInBounds() {
    const std::vector<Color> colors = {Color::Red, Color::Green, Color::Blue,
                                       Color::Yellow};
    const std::vector<FireworkShape> shapes = {
        FireworkShape::Circle, FireworkShape::Star, FireworkShape::Circle,
        FireworkShape::Text};
    const QString text = QStringLiteral("烟花");

    for (unsigned int seed : {1u, 2u, 3u, 7u, 99u}) {
        const ShowArrangement arrangement =
            planShow(colors, shapes, text, false, seed);
        QCOMPARE(static_cast<int>(arrangement.shots.size()), 4);
        QCOMPARE(arrangement.shots[3].shape, FireworkShape::Text);
        QCOMPARE(arrangement.shots[3].text, text);
        for (std::size_t index = 0; index < arrangement.shots.size(); ++index) {
            const FireworkShot& shot = arrangement.shots[index];
            QVERIFY(shot.x >= 0.20 && shot.x <= 0.80);
            QVERIFY(shot.y >= 0.22 && shot.y <= 0.62);
            if (index > 0) {
                const FireworkShot& previous = arrangement.shots[index - 1];
                QVERIFY(std::abs(shot.x - previous.x) >= 0.16 ||
                        std::abs(shot.y - previous.y) >= 0.12);
            }
        }

        for (const QSizeF& canvas :
             {QSizeF(480, 280), QSizeF(300, 200), QSizeF(1280, 700)}) {
            for (const FireworkShot& shot : arrangement.shots) {
                const BurstGeometry geometry = burstGeometry(shot, canvas, false);
                QVERIFY(geometry.radius > 0.0);
                QVERIFY(geometry.center.x() - geometry.radius >= 0.0);
                QVERIFY(geometry.center.x() + geometry.radius <= canvas.width());
                QVERIFY(geometry.center.y() - geometry.radius >= 0.0);
                QVERIFY(geometry.center.y() + geometry.radius <= canvas.height());
            }
        }
    }

    const ShowArrangement lakeside = planShow(colors, shapes, text, true, 42u);
    for (const FireworkShot& shot : lakeside.shots) {
        QVERIFY(shot.y >= 0.30 && shot.y <= 0.48);
        const BurstGeometry geometry = burstGeometry(shot, QSizeF(480, 280), true);
        QVERIFY(geometry.waterline > 0.0);
        QVERIFY(geometry.center.y() + geometry.radius <= geometry.waterline);
        QVERIFY(geometry.center.y() - geometry.radius >= 0.0);
    }
}

void UiWalkthroughTest::rapidMovesKeepCompletionFeedback() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow window(
        std::make_unique<SaveStore>(dir.filePath(QStringLiteral("progress.json"))));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);
    auto* board = window.sortingPage()->board();

    clickTube(window, 1);
    clickTube(window, 0);
    QTest::qWait(50);
    clickTube(window, 2);
    clickTube(window, 1);
    QVERIFY(window.session()->isSolved());
    QTRY_VERIFY_WITH_TIMEOUT(hasCompletionRing(board, 0, Color::Red), 800);
    QTRY_VERIFY_WITH_TIMEOUT(hasCompletionRing(board, 1, Color::Blue), 800);
    clickButton(window, "undoButton");
    QVERIFY(!window.session()->isSolved());
    QVERIFY(!findButton(window, "deliverButton")->isEnabled());
    QVERIFY(!hasCompletionRing(board, 1, Color::Blue));

    clickTube(window, 2);
    clickTube(window, 1);
    clickButton(window, "restartButton");
    QTest::qWait(350);
    QVERIFY(window.session()->completionOrder().empty());
    QVERIFY(!hasCompletionRing(board, 0, Color::Red));
    QVERIFY(!hasCompletionRing(board, 1, Color::Blue));
}

void UiWalkthroughTest::resumeAfterRestartRestoresRun() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = gearedProgress(2);
    seeded.balance = 55;
    seedSave(path, seeded);

    FakeClock clock;
    {
        MainWindow window(std::make_unique<SaveStore>(path), clock.function());
        window.resize(1180, 820);
        window.show();
        QTest::qWait(150);
        QCOMPARE(window.session()->puzzle().level, 2);
        setChallenge(window, "timedChallengeCheck", true);

        replayViaUi(window, {"AD", "CD", "AC"});
        QCOMPARE(static_cast<int>(window.session()->completionOrder().size()), 1);
        const int tube = window.session()->completedTubeFor(Color::Green);
        QVERIFY(tube >= 0);
        clock.advance(3000);
        clickTube(window, 1);
        clickTube(window, 0);  // a fourth move saves 3 s of time
        QTest::qWait(200);
        auto* combo = window.findChild<QComboBox*>(
            QStringLiteral("shapeCombo%1").arg(tube));
        QVERIFY(combo != nullptr);
        chooseShape(combo, FireworkShape::Star);
        QTest::qWait(80);

        window.close();
        QTest::qWait(80);
    }

    FakeClock reloadedClock;
    MainWindow restored(std::make_unique<SaveStore>(path), reloadedClock.function());
    restored.resize(1180, 820);
    restored.show();
    QTest::qWait(150);

    QCOMPARE(restored.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(restored.session()->puzzle().level, 2);
    QCOMPARE(restored.session()->moveCount(), 4);
    QCOMPARE(static_cast<int>(restored.session()->completionOrder().size()), 1);
    QCOMPARE(restored.session()->elapsedMs(), 3000);
    QVERIFY(restored.session()->challenges().timed);
    QVERIFY(restored.session()->challengesLocked());
    QVERIFY(restored.session()->timerRunning());
    QVERIFY(restored.session()->canUndo());
    const int greenTube = restored.session()->completedTubeFor(Color::Green);
    QVERIFY(greenTube >= 0);
    QCOMPARE(restored.session()->tubeShape(greenTube), FireworkShape::Star);
    QVERIFY(restored.sortingPage()->board()->lampOwned());
    QVERIFY(restored.sortingPage()->board()->woodOwned());
    QVERIFY(restored.sortingPage()->loadout().textOwned);
    QCOMPARE(restored.sortingPage()->loadout().customText, QStringLiteral("烟花"));
    saveScreenshot(&restored, QStringLiteral("19-resumed-run"));

    reloadedClock.advance(1000);
    QTest::qWait(220);
    QCOMPARE(restored.session()->elapsedMs(), 4000);

    clickButton(restored, "undoButton");
    QCOMPARE(restored.session()->moveCount(), 3);
    QCOMPARE(restored.session()->tubeShape(greenTube), FireworkShape::Star);
}

void UiWalkthroughTest::autoSaveFailureCanRetry() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);

    window.saveStore()->setWriteFailureForTesting(true);
    clickTube(window, 1);
    QTest::qWait(120);
    QVERIFY(labelText(window, "sortingSaveError").contains(QStringLiteral("自动保存失败")));
    QVERIFY(findButton(window, "sortingRetryButton")->isVisible());
    QVERIFY(window.session()->challengesLocked());
    saveScreenshot(&window, QStringLiteral("20-autosave-error"));

    window.saveStore()->setWriteFailureForTesting(false);
    clickButton(window, "sortingRetryButton");
    QTest::qWait(120);
    QVERIFY(!findButton(window, "sortingRetryButton")->isVisible());

    const SaveLoadResult loaded = SaveStore(path).load();
    QVERIFY(loaded.ok);
    QVERIFY(loaded.run.has_value());
    QVERIFY(loaded.run->locked);
    QVERIFY(loaded.run->moves.empty());
    QCOMPARE(loaded.run->level, 1);
}

void UiWalkthroughTest::legacyV1SaveMigratesToWorkbench() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    {
        QJsonObject root;
        root.insert(QStringLiteral("version"), 1);
        root.insert(QStringLiteral("balance"), 30);
        root.insert(QStringLiteral("maxUnlockedLevel"), 3);
        QJsonArray owned;
        owned.append(QString::fromLatin1(kLampItemId));
        owned.append(QString::fromLatin1(kStarItemId));
        root.insert(QStringLiteral("ownedItems"), owned);
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QJsonDocument(root).toJson());
    }

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);

    QCOMPARE(window.progress().balance, 30);
    QCOMPARE(window.progress().maxUnlockedLevel, 3);
    QVERIFY(isEquipped(window.progress(), kLampItemId));
    QVERIFY(isEquipped(window.progress(), kStarItemId));
    QCOMPARE(window.session()->puzzle().level, 3);
    QVERIFY(labelText(window, "sortingMessage").contains(QStringLiteral("旧版存档已升级")));
    saveScreenshot(&window, QStringLiteral("21-v1-migrated"));

    clickTube(window, 0);  // the first interaction writes v2 and keeps a backup
    QTest::qWait(120);
    QVERIFY(QFile::exists(window.saveStore()->backupFilePath()));

    const SaveLoadResult loaded = SaveStore(path).load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state.version, kSaveVersion);
    QVERIFY(loaded.run.has_value());

    QFile backup(window.saveStore()->backupFilePath());
    QVERIFY(backup.open(QIODevice::ReadOnly));
    const QJsonObject backupRoot = QJsonDocument::fromJson(backup.readAll()).object();
    QCOMPARE(backupRoot.value(QStringLiteral("version")).toInt(), 1);
    QCOMPARE(backupRoot.value(QStringLiteral("balance")).toInt(), 30);
}

void UiWalkthroughTest::restartUnlocksChallengeSelection() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow window(
        std::make_unique<SaveStore>(dir.filePath(QStringLiteral("progress.json"))));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);

    setChallenge(window, "timedChallengeCheck", true);
    clickTube(window, 1);
    QVERIFY(window.session()->challengesLocked());
    auto* check = window.findChild<QCheckBox*>(QStringLiteral("timedChallengeCheck"));
    QVERIFY(check != nullptr);
    QVERIFY(!check->isEnabled());

    clickButton(window, "restartButton");
    QVERIFY(!window.session()->challengesLocked());
    QVERIFY(check->isEnabled());
    QVERIFY(check->isChecked());
    QVERIFY(window.session()->challenges().timed);
    QCOMPARE(window.session()->elapsedMs(), 0);
    QCOMPARE(window.session()->moveCount(), 0);
}

void UiWalkthroughTest::shopPreviewsAreFreeAndTrialsDoNotEquip() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.balance = 100;
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);
    clickButton(window, "sortingShopButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("shopPage"));

    auto* starPreview =
        window.findChild<FireworksWidget*>(QStringLiteral("starPreviewWidget"));
    auto* textPreview =
        window.findChild<FireworksWidget*>(QStringLiteral("textPreviewWidget"));
    QVERIFY(starPreview != nullptr);
    QVERIFY(textPreview != nullptr);
    QVERIFY(starPreview->isStatic());
    QVERIFY(textPreview->isStatic());
    QVERIFY(findButton(window, "previewStarButton")->isEnabled());
    QVERIFY(findButton(window, "previewTextButton")->isEnabled());
    saveScreenshot(&window, QStringLiteral("22-shop-static-previews"));

    QSignalSpy starFinished(starPreview, &FireworksWidget::sequenceFinished);
    clickButton(window, "previewStarButton");
    QTest::qWait(80);
    QVERIFY(starPreview->isPlaying());
    QVERIFY(!ownsItem(window.progress(), kStarItemId));
    QCOMPARE(window.progress().balance, 100);
    QVERIFY(starFinished.wait(4000));
    QVERIFY(starPreview->isStatic());

    auto* edit = window.findChild<QLineEdit*>(QStringLiteral("customTextEdit"));
    QVERIFY(edit != nullptr);
    edit->setText(QStringLiteral("新年"));
    QSignalSpy textFinished(textPreview, &FireworksWidget::sequenceFinished);
    clickButton(window, "previewTextButton");
    QTest::qWait(80);
    QVERIFY(textPreview->isPlaying());
    QVERIFY(!ownsItem(window.progress(), kTextItemId));
    QCOMPARE(window.progress().balance, 100);
    QVERIFY(textFinished.wait(4000));
    QVERIFY(textPreview->isStatic());
    QCOMPARE(textPreview->arrangement().shots.front().text, edit->text());

    // Purchasing the star immediately plays its one trial and equips it.
    clickButton(window, "buyStarButton");
    QTest::qWait(100);
    QCOMPARE(window.progress().balance, 70);
    QVERIFY(ownsItem(window.progress(), kStarItemId));
    QVERIFY(isEquipped(window.progress(), kStarItemId));
    QVERIFY(starPreview->isPlaying());
    saveScreenshot(&window, QStringLiteral("23-star-trial-on-purchase"));
}

void UiWalkthroughTest::showClearsCanvasAfterDeliveryAndReplay_data() {
    QTest::addColumn<bool>("lakeside");
    QTest::newRow("night sky") << false;
    QTest::newRow("lake") << true;
}

void UiWalkthroughTest::showClearsCanvasAfterDeliveryAndReplay() {
    QFETCH(bool, lakeside);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    seedSave(path, lakeside ? gearedProgress() : newProgress());
    MainWindow window(std::make_unique<SaveStore>(path));
    window.show();
    solveLevelOne(window);
    auto* canvas = window.settlementPage()->fireworks();
    QSignalSpy finished(canvas, &FireworksWidget::sequenceFinished);
    QSignalSpy started(canvas, &FireworksWidget::burstStarted);
    clickButton(window, "deliverButton");
    QVERIFY(canvas->isPlaying());
    QCOMPARE(canvas->lakeside(), lakeside);
    const int balance = window.progress().balance;
    QVERIFY(finished.wait(4000));
    const QPixmap captured = canvas->grab();
    QPixmap background(captured.size());
    background.setDevicePixelRatio(captured.devicePixelRatio());
    {
        QPainter painter(&background);
        painter.setRenderHint(QPainter::Antialiasing);
        paintNightSky(painter, QRectF(canvas->rect()));
        if (lakeside) {
            paintWater(painter, canvas->geometryAt(0));
        }
    }
    // Rounded corners are composited over the settlement card by QWidget.
    const int inset = qCeil(16 * captured.devicePixelRatio());
    const QRect interior = QRect(QPoint(), captured.size()).adjusted(inset, inset, -inset, -inset);
    const QImage expected = background.toImage().copy(interior);
    QCOMPARE(captured.toImage().copy(interior).convertToFormat(expected.format()), expected);
    started.clear();
    clickButton(window, "settlementReplayButton");
    QVERIFY(canvas->isPlaying());
    QCOMPARE(started.count(), 1);
    QCOMPARE(started.first().first().toInt(), 0);
    QVERIFY(finished.wait(4000));
    QCOMPARE(canvas->grab().toImage().copy(interior).convertToFormat(expected.format()), expected);
    QCOMPARE(window.progress().balance, balance);
}

void UiWalkthroughTest::lakesideShowUsesDefaultStarAndWrappedColour() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    seedSave(path, gearedProgress(1));

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);

    solveLevelOne(window);
    SortingBoardWidget* board = window.sortingPage()->board();
    const QPoint center = board->tubeCenter(0);
    const QImage frame = board->grab(QRect(center.x() - 90, center.y() - 160, 180, 300))
                             .toImage();
    bool gold = false;
    bool red = false;
    for (int y = 0; y < frame.height(); ++y) {
        for (int x = 0; x < frame.width(); ++x) {
            const QColor pixel = frame.pixelColor(x, y);
            if (pixel.red() > 190 && pixel.green() >= 120 && pixel.green() <= 210 &&
                pixel.blue() < 120) {
                gold = true;
            }
            if (pixel.red() > 150 && pixel.green() < 110 && pixel.blue() < 110) {
                red = true;
            }
        }
    }
    QVERIFY2(gold, "red-gold wrapper should be visible");
    QVERIFY2(red, "the firework main colour should stay visible");
    saveScreenshot(&window, QStringLiteral("24-wrapped-workbench"));

    clickButton(window, "deliverButton");
    QTest::qWait(350);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    const ShowArrangement& arrangement = window.settlementPage()->arrangement();
    QVERIFY(arrangement.lakeside);
    QVERIFY(window.settlementPage()->fireworks()->lakeside());
    QCOMPARE(static_cast<int>(arrangement.shots.size()), 2);
    for (const FireworkShot& shot : arrangement.shots) {
        QCOMPARE(shot.shape, FireworkShape::Star);  // equipped star is the default
    }
    saveScreenshot(&window, QStringLiteral("25-lakeside-star-show"));
}

void UiWalkthroughTest::timeLimitsLeaveHeadroomForReferenceRoutes() {
    struct RouteMeasurement {
        int level;
        OrderType type;
        ChallengeOptions challenges;
        std::vector<std::string> route;
        int limit;
    };

    const std::vector<RouteMeasurement> measurements = {
        {1, OrderType::Normal, ChallengeOptions{true, false},
         referenceRoute(1, OrderType::Normal), 30},
        {2, OrderType::Normal, ChallengeOptions{true, false},
         referenceRoute(2, OrderType::Normal), 60},
        {3, OrderType::Normal, ChallengeOptions{true, false},
         referenceRoute(3, OrderType::Normal), 90},
        {3, OrderType::Preference, ChallengeOptions{true, true},
         referenceRoute(3, OrderType::Preference), 120},
    };

    for (const RouteMeasurement& measurement : measurements) {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("progress.json"));
        ProgressState seeded = newProgress();
        seeded.maxUnlockedLevel = 3;
        seedSave(path, seeded);

        MainWindow window(std::make_unique<SaveStore>(path));
        window.resize(1180, 820);
        window.show();
        QTest::qWait(80);
        window.startOrder(measurement.level);
        setChallenge(window, "timedChallengeCheck", measurement.challenges.timed);
        setChallenge(window, "orderChallengeCheck", measurement.challenges.ordered);
        QCOMPARE(window.session()->timeLimitSeconds(), measurement.limit);

        QElapsedTimer timer;
        timer.start();
        for (const std::string& move : measurement.route) {
            clickTube(window, move[0] - 'A');
            clickTube(window, move[1] - 'A');
        }
        const qint64 elapsed = timer.elapsed();
        QVERIFY(window.session()->isSolved());
        QVERIFY(!window.session()->timedOut());
        QVERIFY2(elapsed < static_cast<qint64>(measurement.limit) * 1000,
                 "reference route must fit the configured time limit");
        qInfo("calibration: level %d %s route took %lld ms (limit %d s, %.0f%% used)",
              measurement.level,
              measurement.type == OrderType::Preference ? "ordered" : "normal",
              static_cast<long long>(elapsed), measurement.limit,
              100.0 * static_cast<double>(elapsed) /
                  (static_cast<double>(measurement.limit) * 1000.0));
    }
}

void UiWalkthroughTest::walksThroughAllThreeLevels() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);

    // Level 1 → settlement → next order unlocks level 2.
    QCOMPARE(window.session()->puzzle().level, 1);
    solveLevelOne(window);
    clickButton(window, "deliverButton");
    QTest::qWait(300);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, 30);
    QCOMPARE(window.progress().maxUnlockedLevel, 2);

    clickButton(window, "settlementNextButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(window.session()->puzzle().level, 2);
    replayViaUi(window, referenceRoute(2, OrderType::Normal));
    QVERIFY(window.session()->isSolved());
    clickButton(window, "deliverButton");
    QTest::qWait(300);
    QCOMPARE(window.progress().balance, 60);
    QCOMPARE(window.progress().maxUnlockedLevel, 3);

    clickButton(window, "settlementDeskButton");
    QCOMPARE(labelText(window, "levelStatus3"), QStringLiteral("已开放"));
    clickButton(window, "acceptLevel3");
    QCOMPARE(window.session()->puzzle().level, 3);
    QVERIFY(!window.session()->challenges().timed);
    QVERIFY(!window.session()->challenges().ordered);
    QVERIFY(window.session()->canChangeChallenges());
    replayViaUi(window, referenceRoute(3, OrderType::Normal));
    QVERIFY(window.session()->isSolved());
    clickButton(window, "deliverButton");
    QTest::qWait(300);
    QCOMPARE(window.progress().balance, 90);
    QCOMPARE(window.progress().maxUnlockedLevel, 3);
    QCOMPARE(findButton(window, "settlementNextButton")->text(),
             QStringLiteral("重玩本关"));
    saveScreenshot(&window, QStringLiteral("26-three-level-walkthrough"));

    clickButton(window, "settlementNextButton");
    QCOMPARE(window.session()->puzzle().level, 3);
    QCOMPARE(window.progress().maxUnlockedLevel, 3);
    replayViaUi(window, referenceRoute(3, OrderType::Normal));
    QVERIFY(window.session()->isSolved());
    clickButton(window, "deliverButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, 120);
    clickButton(window, "settlementDeskButton");
    QCOMPARE(labelText(window, "levelStatus3"), QStringLiteral("已通关 · 可重玩"));
    QVERIFY(findButton(window, "acceptLevel4") == nullptr);

    window.close();
    MainWindow restored(std::make_unique<SaveStore>(path));
    restored.show();
    clickButton(restored, "historyButton");
    QCOMPARE(restored.progress().balance, 120);
    QCOMPARE(labelText(restored, "levelStatus3"), QStringLiteral("已通关 · 可重玩"));
    QVERIFY(findButton(restored, "acceptLevel4") == nullptr);
}

void UiWalkthroughTest::thirdLevelNeverOpensAFourth() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.maxUnlockedLevel = 3;
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);
    QCOMPARE(window.session()->puzzle().level, 3);

    setChallenge(window, "timedChallengeCheck", true);
    setChallenge(window, "orderChallengeCheck", true);
    replayViaUi(window, referenceRoute(3, OrderType::Normal));
    QVERIFY(window.session()->isSolved());
    clickButton(window, "deliverButton");
    QTest::qWait(300);
    QCOMPARE(window.progress().balance, 40);
    QCOMPARE(window.progress().maxUnlockedLevel, 3);
    QCOMPARE(findButton(window, "settlementNextButton")->text(),
             QStringLiteral("重玩本关"));

    clickButton(window, "settlementNextButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(window.session()->puzzle().level, 3);
    QCOMPARE(window.progress().maxUnlockedLevel, 3);
    QVERIFY(window.session()->canChangeChallenges());
    QVERIFY(!window.session()->challenges().timed);
    QVERIFY(!window.session()->challenges().ordered);
    clickButton(window, "historyButton");
    QVERIFY(findButton(window, "acceptLevel4") == nullptr);
    QVERIFY(findButton(window, "acceptLevel3") != nullptr);
}

QTEST_MAIN(UiWalkthroughTest)

#include "test_ui.moc"
