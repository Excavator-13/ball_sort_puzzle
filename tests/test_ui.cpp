#include "core/Levels.h"
#include "persistence/SaveStore.h"
#include "ui/FireworksWidget.h"
#include "ui/MainWindow.h"
#include "ui/OrderDeskPage.h"
#include "ui/SettlementPage.h"
#include "ui/ShopPage.h"
#include "ui/SortingBoardWidget.h"
#include "ui/SortingPage.h"

#include <QDir>
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

using namespace fireworks;
using namespace ui;

namespace {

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

void clickButton(MainWindow& window, const char* objectName) {
    QPushButton* button = findButton(window, objectName);
    QVERIFY2(button != nullptr, objectName);
    QVERIFY2(button->isEnabled(), objectName);
    QTest::mouseClick(button, Qt::LeftButton);
    QTest::qWait(30);
}

void clickTube(MainWindow& window, int index) {
    SortingBoardWidget* board = window.sortingPage()->board();
    QVERIFY(board != nullptr);
    QTest::mouseClick(board, Qt::LeftButton, Qt::NoModifier,
                      board->tubeCenter(index));
    QTest::qWait(20);
}

void replayViaUi(MainWindow& window, const std::vector<std::string>& route,
                 int pauseMs = 45) {
    for (const std::string& move : route) {
        const int from = move[0] - 'A';
        const int to = move[1] - 'A';
        clickTube(window, from);
        clickTube(window, to);
        QTest::qWait(pauseMs);
    }
    QTest::qWait(700);
}

void solveLevelOne(MainWindow& window) {
    clickButton(window, "acceptLevel1");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    clickTube(window, 1);
    clickTube(window, 0);
    QTest::qWait(900);
    clickTube(window, 2);
    clickTube(window, 1);
    QTest::qWait(900);
    QVERIFY(window.sortingPage()->session()->isSolved());
}

void openShopAfterLevelOne(MainWindow& window) {
    solveLevelOne(window);
    clickButton(window, "deliverButton");
    QTest::qWait(250);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    clickButton(window, "settlementShopButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("shopPage"));
}

void verifyDeliveryShow(MainWindow& window, const QString& expectedColors, bool starShape) {
    auto* fireworks = window.settlementPage()->fireworks();
    QString colors;
    bool shapeMatches = true;
    const auto started = QObject::connect(fireworks, &FireworksWidget::burstStarted,
                                          fireworks, [&](int, Color color) {
        colors.append(QLatin1Char(colorCode(color)));
        shapeMatches = shapeMatches && (fireworks->starShape() == starShape);
    });
    QSignalSpy finished(fireworks, &FireworksWidget::sequenceFinished);

    clickButton(window, "deliverButton");
    const bool completed = finished.size() == 1 || finished.wait(6000);
    QObject::disconnect(started);
    QVERIFY(completed);
    QCOMPARE(finished.size(), 1);
    QCOMPARE(colors, expectedColors);
    QVERIFY(shapeMatches);
    QVERIFY(!fireworks->isPlaying());
    QVERIFY(labelText(window, "settlementBurstLabel").contains(QStringLiteral("演出结束")));
}

bool hasCompletionRing(SortingBoardWidget* board, int tubeIndex, Color color) {
    const QPoint center = board->tubeCenter(tubeIndex);
    // The first level has 148 px tubes. Sample outside the tube to exclude
    // the finished payload and inside the area reached by the expanding ring.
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
    void newSaveOnlyOpensFirstLevel();
    void selectionAndIllegalTargetFeedback();
    void levelThreeNormalAndPreferenceShareBoard();
    void lampPurchasePathAndPersistence();
    void starAndPreferencePath();
    void settlementPlaysEveryFirework();
    void rapidMovesKeepCompletionFeedback();
    void deliverySaveFailureRetriesOnce();
    void purchaseSaveFailureRetriesOnce();
    void doubleDeliveryClickPaysOnce();
    void abandonClearsRunButKeepsProgress();
    void undoAndRestartRefreshPreferenceUi();
};

void UiWalkthroughTest::newSaveOnlyOpensFirstLevel() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow window(std::make_unique<SaveStore>(dir.filePath(QStringLiteral("progress.json"))));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);

    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    QCOMPARE(window.progress().balance, 0);
    QCOMPARE(window.progress().maxUnlockedLevel, 1);
    QCOMPARE(labelText(window, "deskBalanceLabel"), QStringLiteral("¥0"));
    QCOMPARE(labelText(window, "levelStatus1"), QStringLiteral("已开放"));
    QCOMPARE(labelText(window, "levelStatus2"), QStringLiteral("未开放"));
    QCOMPARE(labelText(window, "levelStatus3"), QStringLiteral("未开放"));
    QVERIFY(findButton(window, "acceptLevel1")->isEnabled());
    QVERIFY(!findButton(window, "acceptLevel2")->isEnabled());
    QVERIFY(!findButton(window, "acceptLevel3")->isEnabled());
    QVERIFY(!findButton(window, "acceptLevel3Preference")->isEnabled());

    saveScreenshot(&window, QStringLiteral("01-order-desk-new-save"));
}

void UiWalkthroughTest::selectionAndIllegalTargetFeedback() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow window(std::make_unique<SaveStore>(dir.filePath(QStringLiteral("progress.json"))));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);
    clickButton(window, "acceptLevel1");

    clickTube(window, 1);  // B: top red, A is a legal target
    QCOMPARE(window.sortingPage()->session()->selected(), 1);
    QVERIFY(findButton(window, "undoButton")->isEnabled() == false);
    saveScreenshot(&window, QStringLiteral("20-selected-tube-and-legal-target"));

    clickTube(window, 2);  // C: top blue, illegal target for a red ball
    QCOMPARE(window.sortingPage()->session()->selected(), 1);
    QCOMPARE(window.sortingPage()->session()->moveCount(), 0);
    QVERIFY(!window.sortingPage()->session()->canUndo());
    saveScreenshot(&window, QStringLiteral("21-illegal-target-keeps-selection"));

    clickTube(window, 0);  // now perform the legal move
    QCOMPARE(window.sortingPage()->session()->selected(), -1);
    QCOMPARE(window.sortingPage()->session()->moveCount(), 1);
    QTest::qWait(120);
    saveScreenshot(&window, QStringLiteral("22-ball-move-animation"));
    QTest::qWait(700);
    QVERIFY(window.sortingPage()->session()->isTubeComplete(0));
}

void UiWalkthroughTest::levelThreeNormalAndPreferenceShareBoard() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString savePath = dir.filePath(QStringLiteral("progress.json"));
    {
        ProgressState seeded = newProgress();
        seeded.maxUnlockedLevel = 3;
        SaveStore store(savePath);
        QVERIFY(store.save(seeded));
    }
    MainWindow window(std::make_unique<SaveStore>(savePath));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);

    clickButton(window, "acceptLevel3");
    QCOMPARE(window.sortingPage()->session()->puzzle().type, OrderType::Normal);
    QVERIFY(!window.findChild<QWidget*>(QStringLiteral("preferencePanel"))->isVisible());
    const std::vector<Tube> normalBoard = window.sortingPage()->session()->state().tubes;
    saveScreenshot(&window, QStringLiteral("23-level-three-normal"));
    clickButton(window, "abandonButton");

    clickButton(window, "acceptLevel3Preference");
    QCOMPARE(window.sortingPage()->session()->puzzle().type, OrderType::Preference);
    QVERIFY(window.findChild<QWidget*>(QStringLiteral("preferencePanel"))->isVisible());
    QVERIFY(window.sortingPage()->session()->state().tubes == normalBoard);
    QCOMPARE(labelText(window, "preferenceStatusLabel"), QStringLiteral("待达成"));
    saveScreenshot(&window, QStringLiteral("24-level-three-preference"));
}

void UiWalkthroughTest::lampPurchasePathAndPersistence() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString savePath = dir.filePath(QStringLiteral("progress.json"));

    {
        MainWindow window(std::make_unique<SaveStore>(savePath));
        window.resize(1180, 820);
        window.show();
        QTest::qWait(150);

        clickButton(window, "acceptLevel1");
        QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
        saveScreenshot(&window, QStringLiteral("02-level-one-start"));

        clickTube(window, 1);
        clickTube(window, 0);
        QTest::qWait(900);
        QCOMPARE(static_cast<int>(window.sortingPage()->session()->completionOrder().size()), 1);
        clickTube(window, 2);
        clickTube(window, 1);
        QTest::qWait(1000);
        QVERIFY(window.sortingPage()->session()->isSolved());
        QVERIFY(findButton(window, "deliverButton")->isEnabled());
        QVERIFY(findButton(window, "deliverButton")->text().contains(QStringLiteral("30")));
        saveScreenshot(&window, QStringLiteral("03-level-one-complete"));

        clickButton(window, "deliverButton");
        QTest::qWait(450);
        QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
        QCOMPARE(window.progress().balance, 30);
        QCOMPARE(window.progress().maxUnlockedLevel, 2);
        QCOMPARE(labelText(window, "settlementBaseLabel"), QStringLiteral("¥30"));
        QCOMPARE(labelText(window, "settlementBalanceLabel"), QStringLiteral("¥30"));
        QCOMPARE(labelText(window, "settlementTipLabel"), QStringLiteral("¥0"));
        QVERIFY(window.settlementPage()->fireworks()->isPlaying());
        saveScreenshot(&window, QStringLiteral("04-level-one-settlement"));

        clickButton(window, "settlementShopButton");
        QCOMPARE(window.currentPageName(), QStringLiteral("shopPage"));
        QCOMPARE(labelText(window, "shopBalanceLabel"), QStringLiteral("¥30"));
        QCOMPARE(labelText(window, "lampStatusLabel"), QStringLiteral("可购买"));
        saveScreenshot(&window, QStringLiteral("05-shop-with-thirty"));

        clickButton(window, "buyLampButton");
        QTest::qWait(200);
        QCOMPARE(window.progress().balance, 0);
        QVERIFY(ownsLamp(window.progress()));
        QCOMPARE(labelText(window, "lampStatusLabel"), QStringLiteral("已拥有 · 已生效"));
        QVERIFY(labelText(window, "starStatusLabel").contains(QStringLiteral("余额不足")));
        QVERIFY(!findButton(window, "buyLampButton")->isEnabled());
        saveScreenshot(&window, QStringLiteral("06-shop-lamp-bought"));

        QVERIFY(findButton(window, "buyStarButton")->isEnabled());
        clickButton(window, "buyStarButton");
        QTest::qWait(100);
        QVERIFY(labelText(window, "shopMessage").contains(QStringLiteral("余额不足")));
        QCOMPARE(window.progress().balance, 0);
        QVERIFY(!ownsStar(window.progress()));
        saveScreenshot(&window, QStringLiteral("07-shop-insufficient"));

        clickButton(window, "shopBackButton");
        QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
        QVERIFY(findButton(window, "acceptLevel2")->isEnabled());
        QCOMPARE(labelText(window, "levelStatus2"), QStringLiteral("已开放"));
        saveScreenshot(&window, QStringLiteral("08-desk-level-two-open"));

        clickButton(window, "acceptLevel2");
        QTest::qWait(120);
        QVERIFY(window.sortingPage()->board()->lampOwned());
        saveScreenshot(&window, QStringLiteral("09-level-two-lamp"));
    }

    // Restart from the same save file: balance, ownership and unlock survive.
    {
        MainWindow window(std::make_unique<SaveStore>(savePath));
        window.resize(1180, 820);
        window.show();
        QTest::qWait(150);
        QCOMPARE(window.progress().balance, 0);
        QVERIFY(ownsLamp(window.progress()));
        QCOMPARE(window.progress().maxUnlockedLevel, 2);
        QCOMPARE(labelText(window, "levelStatus2"), QStringLiteral("已开放"));
        clickButton(window, "acceptLevel2");
        QTest::qWait(120);
        QVERIFY(window.sortingPage()->board()->lampOwned());
        saveScreenshot(&window, QStringLiteral("10-after-restart-lamp-restored"));
    }
}

void UiWalkthroughTest::starAndPreferencePath() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow window(std::make_unique<SaveStore>(dir.filePath(QStringLiteral("progress.json"))));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);

    openShopAfterLevelOne(window);
    clickButton(window, "buyStarButton");
    QTest::qWait(450);
    QCOMPARE(window.progress().balance, 0);
    QVERIFY(ownsStar(window.progress()));
    QCOMPARE(labelText(window, "starStatusLabel"), QStringLiteral("已拥有 · 已生效"));
    QVERIFY(window.shopPage()->findChild<FireworksWidget*>(QStringLiteral("starPreviewWidget"))
                ->isPlaying());
    saveScreenshot(&window, QStringLiteral("11-shop-star-preview"));

    clickButton(window, "shopBackButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    clickButton(window, "acceptLevel2");
    QTest::qWait(100);
    replayViaUi(window, referenceRoute(2, OrderType::Normal));
    QVERIFY(window.sortingPage()->session()->isSolved());
    clickButton(window, "deliverButton");
    QTest::qWait(500);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QVERIFY(window.settlementPage()->fireworks()->starShape());
    QCOMPARE(window.progress().balance, 30);
    QCOMPARE(window.progress().maxUnlockedLevel, 3);
    saveScreenshot(&window, QStringLiteral("12-star-settlement-level-two"));

    clickButton(window, "settlementDeskButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    QVERIFY(findButton(window, "acceptLevel3Preference")->isEnabled());
    clickButton(window, "acceptLevel3Preference");
    QTest::qWait(120);
    QCOMPARE(window.sortingPage()->session()->puzzle().type, OrderType::Preference);
    saveScreenshot(&window, QStringLiteral("13-level-three-preference-start"));

    replayViaUi(window, referenceRoute(3, OrderType::Preference));
    QVERIFY(window.sortingPage()->session()->isSolved());
    QCOMPARE(labelText(window, "preferenceStatusLabel"), QStringLiteral("已达成 · 小费 +¥10"));
    QCOMPARE(labelText(window, "completionSummary"),
             QStringLiteral("红色 → 绿色 → 黄色 → 蓝色"));
    saveScreenshot(&window, QStringLiteral("14-preference-met"));

    verifyDeliveryShow(window, QStringLiteral("RGYB"), true);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, 70);
    QCOMPARE(labelText(window, "settlementTipLabel"), QStringLiteral("+¥10"));
    QCOMPARE(labelText(window, "settlementBalanceLabel"), QStringLiteral("¥70"));
    saveScreenshot(&window, QStringLiteral("15-preference-settlement"));

    clickButton(window, "settlementDeskButton");
    clickButton(window, "acceptLevel3Preference");
    QTest::qWait(100);
    replayViaUi(window, referenceRoute(3, OrderType::Normal));
    QVERIFY(window.sortingPage()->session()->isSolved());
    QCOMPARE(labelText(window, "preferenceStatusLabel"), QStringLiteral("顺序冲突"));
    QCOMPARE(labelText(window, "completionSummary"),
             QStringLiteral("红色 → 蓝色 → 绿色 → 黄色"));
    saveScreenshot(&window, QStringLiteral("16-preference-conflict"));

    clickButton(window, "deliverButton");
    QTest::qWait(500);
    QCOMPARE(window.progress().balance, 100);
    QCOMPARE(labelText(window, "settlementTipLabel"), QStringLiteral("未达成"));
    saveScreenshot(&window, QStringLiteral("17-conflict-settlement"));
}

void UiWalkthroughTest::settlementPlaysEveryFirework() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow window(std::make_unique<SaveStore>(dir.filePath(QStringLiteral("progress.json"))));
    window.show();

    solveLevelOne(window);
    verifyDeliveryShow(window, QStringLiteral("RB"), false);
    clickButton(window, "settlementShopButton");
    clickButton(window, "buyStarButton");
    clickButton(window, "shopBackButton");
    solveLevelOne(window);
    verifyDeliveryShow(window, QStringLiteral("RB"), true);
}

void UiWalkthroughTest::rapidMovesKeepCompletionFeedback() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow window(std::make_unique<SaveStore>(dir.filePath(QStringLiteral("progress.json"))));
    window.resize(1180, 820);
    window.show();
    clickButton(window, "acceptLevel1");
    auto* board = window.sortingPage()->board();

    clickTube(window, 1);
    clickTube(window, 0);
    QTest::qWait(50);
    clickTube(window, 2);
    clickTube(window, 1);
    QVERIFY(window.sortingPage()->session()->isSolved());
    QTRY_VERIFY_WITH_TIMEOUT(hasCompletionRing(board, 0, Color::Red), 800);
    QTRY_VERIFY_WITH_TIMEOUT(hasCompletionRing(board, 1, Color::Blue), 800);
    clickButton(window, "undoButton");
    QVERIFY(!window.sortingPage()->session()->isSolved());
    QVERIFY(!findButton(window, "deliverButton")->isEnabled());
    QVERIFY(!hasCompletionRing(board, 1, Color::Blue));

    clickTube(window, 2);
    clickTube(window, 1);
    clickButton(window, "restartButton");
    QTest::qWait(350);
    QVERIFY(window.sortingPage()->session()->completionOrder().empty());
    QVERIFY(!hasCompletionRing(board, 0, Color::Red));
    QVERIFY(!hasCompletionRing(board, 1, Color::Blue));
}

void UiWalkthroughTest::deliverySaveFailureRetriesOnce() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString savePath = dir.filePath(QStringLiteral("progress.json"));
    MainWindow window(std::make_unique<SaveStore>(savePath));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);
    solveLevelOne(window);

    window.saveStore()->setWriteFailureForTesting(true);
    clickButton(window, "deliverButton");
    QTest::qWait(150);
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(window.progress().balance, 0);
    QVERIFY(window.sortingPage()->session()->delivered());
    QVERIFY(labelText(window, "sortingMessage").contains(QStringLiteral("存档写入失败")));
    QVERIFY(findButton(window, "sortingRetryButton")->isVisible());
    saveScreenshot(&window, QStringLiteral("18-delivery-save-error"));

    // Repeated delivery clicks cannot grant a second payment while unsaved.
    QMetaObject::invokeMethod(findButton(window, "deliverButton"), "click");
    QMetaObject::invokeMethod(findButton(window, "deliverButton"), "click");
    QTest::qWait(100);
    QCOMPARE(window.progress().balance, 0);
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));

    window.saveStore()->setWriteFailureForTesting(false);
    clickButton(window, "sortingRetryButton");
    QTest::qWait(350);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, 30);

    const SaveLoadResult loaded = SaveStore(savePath).load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state.balance, 30);
    QCOMPARE(loaded.state.maxUnlockedLevel, 2);
}

void UiWalkthroughTest::purchaseSaveFailureRetriesOnce() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString savePath = dir.filePath(QStringLiteral("progress.json"));
    MainWindow window(std::make_unique<SaveStore>(savePath));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);
    openShopAfterLevelOne(window);
    QCOMPARE(window.progress().balance, 30);

    window.saveStore()->setWriteFailureForTesting(true);
    clickButton(window, "buyLampButton");
    QTest::qWait(120);
    QCOMPARE(window.progress().balance, 30);
    QVERIFY(!ownsLamp(window.progress()));
    QVERIFY(labelText(window, "shopMessage").contains(QStringLiteral("购买未保存")));
    QVERIFY(findButton(window, "shopRetryButton")->isVisible());

    // A second click retries the same candidate and still must not double-deduct.
    clickButton(window, "buyLampButton");
    QTest::qWait(100);
    QCOMPARE(window.progress().balance, 30);

    window.saveStore()->setWriteFailureForTesting(false);
    clickButton(window, "shopRetryButton");
    QTest::qWait(200);
    QCOMPARE(window.progress().balance, 0);
    QVERIFY(ownsLamp(window.progress()));
    QVERIFY(labelText(window, "shopMessage").contains(QStringLiteral("已购买")));
    const SaveLoadResult loaded = SaveStore(savePath).load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state.balance, 0);
    QVERIFY(ownsLamp(loaded.state));
}

void UiWalkthroughTest::doubleDeliveryClickPaysOnce() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString savePath = dir.filePath(QStringLiteral("progress.json"));
    MainWindow window(std::make_unique<SaveStore>(savePath));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);
    solveLevelOne(window);

    QPushButton* deliver = findButton(window, "deliverButton");
    QVERIFY(deliver != nullptr);
    QMetaObject::invokeMethod(deliver, "click");
    QMetaObject::invokeMethod(deliver, "click");
    QMetaObject::invokeMethod(deliver, "click");
    QTest::qWait(250);

    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, 30);
    const SaveLoadResult loaded = SaveStore(savePath).load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state.balance, 30);
    QCOMPARE(loaded.state.maxUnlockedLevel, 2);
}

void UiWalkthroughTest::abandonClearsRunButKeepsProgress() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow window(std::make_unique<SaveStore>(dir.filePath(QStringLiteral("progress.json"))));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);

    clickButton(window, "acceptLevel1");
    clickTube(window, 1);
    clickTube(window, 0);
    QTest::qWait(700);
    QCOMPARE(static_cast<int>(window.sortingPage()->session()->completionOrder().size()), 1);

    clickButton(window, "abandonButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    QCOMPARE(window.progress().balance, 0);
    QCOMPARE(window.progress().maxUnlockedLevel, 1);
    QVERIFY(labelText(window, "deskMessage").contains(QStringLiteral("已放弃")));

    clickButton(window, "acceptLevel1");
    QCOMPARE(window.sortingPage()->session()->moveCount(), 0);
    QVERIFY(window.sortingPage()->session()->completionOrder().empty());
    QCOMPARE(static_cast<int>(window.sortingPage()->session()->tubes()[0].size()), 3);
}

void UiWalkthroughTest::undoAndRestartRefreshPreferenceUi() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString savePath = dir.filePath(QStringLiteral("progress.json"));
    {
        ProgressState seeded = newProgress();
        seeded.maxUnlockedLevel = 3;
        SaveStore store(savePath);
        QVERIFY(store.save(seeded));
    }
    MainWindow window(std::make_unique<SaveStore>(savePath));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);

    clickButton(window, "acceptLevel3Preference");
    const std::vector<std::string> route = referenceRoute(3, OrderType::Normal);
    replayViaUi(window, std::vector<std::string>(route.begin(), route.begin() + 10));
    QCOMPARE(labelText(window, "preferenceStatusLabel"), QStringLiteral("顺序冲突"));

    clickButton(window, "undoButton");
    QTest::qWait(150);
    QCOMPARE(labelText(window, "preferenceStatusLabel"), QStringLiteral("待达成"));
    QCOMPARE(labelText(window, "completionSummary"), QStringLiteral("红色"));
    saveScreenshot(&window, QStringLiteral("19-undo-fixes-conflict"));

    clickButton(window, "restartButton");
    QTest::qWait(100);
    QCOMPARE(labelText(window, "completionSummary"), QStringLiteral("尚无成品"));
    QVERIFY(window.sortingPage()->session()->completionOrder().empty());
    QCOMPARE(window.sortingPage()->session()->moveCount(), 0);
    QCOMPARE(window.sortingPage()->session()->puzzle().type, OrderType::Preference);
    QVERIFY(!findButton(window, "undoButton")->isEnabled());
}

QTEST_MAIN(UiWalkthroughTest)

#include "test_ui.moc"
