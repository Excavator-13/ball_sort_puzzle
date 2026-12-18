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
#include <QTabBar>
#include <QFontDatabase>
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
#include <algorithm>
#include <functional>
#include <set>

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

void chooseShape(QPushButton* badge, FireworkShape shape,
                 const QString& phrase = QString()) {
    badge->click();
    auto* choice = badge->findChild<QPushButton*>(QString("choice%1").arg(int(shape)));
    QVERIFY(choice && choice->isVisible());
    choice->click();
    if (isTextShape(shape)) {
        QPushButton* chosen = nullptr;
        for (QPushButton* candidate :
             badge->findChildren<QPushButton*>(
                 QRegularExpression("^phraseButton\\d+$"))) {
            if (candidate->isVisible() &&
                (phrase.isEmpty() || candidate->text() == phrase)) {
                chosen = candidate;
                break;
            }
        }
        QVERIFY2(chosen != nullptr, qPrintable(shapeName(shape)));
        chosen->click();
    }
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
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
    state.textPhrases[kTextItemId] = {"烟花"};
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

bool boardHasBallColor(SortingBoardWidget* board, Color color) {
    const QColor target = ballColor(color);
    return boardHasPixel(board, [&target](const QColor& pixel) {
        return pixel.alpha() > 200 &&
               std::abs(pixel.red() - target.red()) < 45 &&
               std::abs(pixel.green() - target.green()) < 45 &&
               std::abs(pixel.blue() - target.blue()) < 45;
    });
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
    void initTestCase() {
        const QString path = qEnvironmentVariable("FIREWORKS_TEST_FONT");
        if (path.isEmpty()) return;
        const int id = QFontDatabase::addApplicationFont(path);
        QVERIFY2(id >= 0, qPrintable(path));
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
        for (const QString& family : QFontDatabase::applicationFontFamilies(id))
            QFontDatabase::addApplicationFallbackFontFamily(QChar::Script_Han, family);
#endif
    }

    void startupOpensWorkbenchWithLevelOne();
    void historyListsThreeFixedLevels();
    void historyPaginationJumpAndSwitchCancel();
    void legacyV2HistoryResumesSavedChallenges_data();
    void legacyV2HistoryResumesSavedChallenges();
    void legacyV2CompletionMarkerOpensFourth_data();
    void legacyV2CompletionMarkerOpensFourth();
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
    void letteringStaysAtLaunch() {
        FireworkShot shot;
        shot.color = Color::Red;
        for (auto style : {FireworkShape::Text, FireworkShape::Letter}) {
            shot.shape = style;
            for (double x : {.2, .8}) {
                shot.x = x;
                for (const auto& phrase : {QStringLiteral("你好"), QStringLiteral("夏夜烟花寄语")}) {
                    shot.text = phrase;
                    const auto g = burstGeometry(shot, {360, 220}, true);
                    const auto bounds = buildTargets(shot, g).textPath.boundingRect();
                    QVERIFY(g.canvas.contains(bounds));
                    QVERIFY(QLineF(bounds.center(), g.center).length() < .01);
                    if (phrase.size() == 2) {
                        QCOMPARE(g.center.x(), x * 360);
                        QVERIFY(bounds.height() < .8 * g.radius);
                    }
                }
            }
        }
    }

    void particleLettering() {
        const QString phrase = QStringLiteral("夏夜烟花寄语");
        std::vector<FireworkShape> styles(8, FireworkShape::Circle);
        styles[2] = FireworkShape::Letter;
        styles[3] = FireworkShape::Text;
        const auto show = planShow(std::vector<Color>(8, Color::Red), styles,
                                   phrase, true, 42, phrase);
        QVERIFY(show.shots[3].startMs >= show.shots[2].startMs + 2600);
        QVERIFY(show.shots[4].startMs > show.shots[3].startMs + 1800);
        for (int scale : {1, 2}) {
            QImage previous;
            for (int index : {2, 3}) {
                const auto& shot = show.shots[index];
                const auto g = burstGeometry(shot, QSizeF(360, 220), true);
                const auto t = buildTargets(shot, g, scale);
                QCOMPARE(t.textPath.fillRule(), Qt::WindingFill);
                QVERIFY(t.points.size() > 300);
                auto single = shot;
                single.text = QStringLiteral("田");
                const auto one = buildTargets(single, g, scale);
                QVERIFY(!one.points.empty());
                QVERIFY(one.points != buildTargets(single, burstGeometry(single, {720,440}, true), scale).points);
                for (const auto* layout : {&one, &t}) {
                    const auto box = layout->textPath.boundingRect();
                    QVERIFY(g.canvas.contains(box));
                    for (int y = box.top(); y < box.bottom(); y += 2)
                        for (int x = box.left(); x < box.right(); x += 2) {
                            const QPointF p(x,y);
                            if (!layout->textPath.contains(p)) continue;
                            QVERIFY(std::any_of(layout->points.begin(), layout->points.end(),
                                [&](QPointF q) { return QLineF(p,q).length() < 2*layout->spacing; }));
                        }
                }
                auto frame = [&](int age, const BurstTargets& targets) {
                    QImage image(360*scale, 220*scale, QImage::Format_ARGB32_Premultiplied);
                    image.setDevicePixelRatio(scale);
                    image.fill(Qt::black);
                    QPainter painter(&image);
                    paintNightSky(painter, g.canvas);
                    paintWater(painter, g);
                    paintBurst(painter, g, shot, targets, shot.progress(age));
                    paintReflection(painter, g, shot, targets, shot.progress(age));
                    painter.end();
                    return image;
                };
                const auto replay = buildTargets(shot, g, scale);
                QElapsedTimer timer;
                timer.start();
                for (int age = 550; age <= 1800; age += 50)
                    frame(age, t);
                qInfo() << scale << index << "ms/frame" << timer.nsecsElapsed()/26e6;
                for (int age : {550, 1175, 1800, 2200}) {
                    const auto image = frame(age, t);
                    QCOMPARE(image, frame(age, replay));
                    QVERIFY(image != frame(2600, t));
                    if (qEnvironmentVariableIsSet("CAPTURE_LETTERS"))
                        QVERIFY(image.save(QString("lake-%1-%2-%3.png").arg(scale).arg(index).arg(age)));
                }
                QVERIFY(frame(550, t) != frame(1800, t));
                QVERIFY(previous != frame(1175, t));
                previous = frame(1175, t);
            }
        }
        if (qEnvironmentVariableIsSet("CAPTURE_LETTERS")) {
            FireworksWidget live;
            live.resize(live.minimumSize());
            live.show();
            live.playArrangement(show);
            QElapsedTimer clock;
            clock.start();
            for (int i : {2, 3}) {
                for (int age : {570, 1175, 1770}) {
                    QTest::qWait(show.shots[i].startMs + age - clock.elapsed());
                    QVERIFY(live.grab().save(QString("mixed-%1-%2-%3.png")
                        .arg(live.devicePixelRatioF()).arg(i).arg(age)));
                }
            }
        }
        auto early = show;
        early.shots = {show.shots[2], show.shots[4]};
        early.shots[0].startMs = 0;
        early.shots[1].startMs = 500;
        FireworksWidget widget;
        QSignalSpy finished(&widget, &FireworksWidget::sequenceFinished);
        widget.playArrangement(early);
        QTest::qWait(2100);
        QVERIFY(widget.isPlaying());
        QVERIFY(finished.wait(1500));
    }

    void festivalSchedule() {
        std::vector<Color> colors(8, Color::Red);
        std::vector<FireworkShape> shapes(8, FireworkShape::Sakura);
        auto show = planShow(colors, shapes, {}, false, 42, {}, true);
        std::set<int> gaps;
        for (int i = 1; i < 8; ++i) {
            int gap = show.shots[i].startMs - show.shots[i-1].startMs;
            QVERIFY(gap >= 250 && gap < FireworksWidget::kShotDurationMs);
            gaps.insert(gap);
        }
        QVERIFY(gaps.size() > 1);
        shapes[2] = FireworkShape::Letter;
        shapes[3] = FireworkShape::Text;
        auto mixed = planShow(colors, shapes, "新年", true, 42, "夏夜");
        for (int i = 2; i <= 4; ++i)
            QVERIFY(mixed.shots[i].startMs - mixed.shots[i-1].startMs >= 1100);
        QCOMPARE(mixed.shots[2].text, QString("夏夜"));
        FireworksWidget canvas;
        canvas.resize(820,410);
        canvas.show();
        canvas.playArrangement(show);
        QTest::qWait(770);
        saveScreenshot(&canvas, "festival");
        canvas.playArrangement(mixed);
        QTest::qWait(mixed.shots[2].startMs + 640);
        saveScreenshot(&canvas, "letter-lake");
    }
    void fireworksGeometryStaysInBounds();
    void rapidMovesKeepCompletionFeedback();
    void resumeAfterRestartRestoresRun();
    void generatedRunRestoresAfterRestart();
    void autoSaveFailureCanRetry();
    void legacyV1SaveMigratesToWorkbench();
    void restartUnlocksChallengeSelection();
    void shopPreviewsAreFreeAndTrialsDoNotEquip();
    void showClearsCanvasAfterDeliveryAndReplay_data();
    void showClearsCanvasAfterDeliveryAndReplay();
    void lakesideShowUsesDefaultStarAndWrappedColour();
    void timeLimitsLeaveHeadroomForReferenceRoutes();
    void walksThroughAllThreeLevels();
    void thirdLevelOpensFourthGeneratedOrder();
    void tenTubeEightColorShowAndShapeControls();
    void generatedHighLevelDeliveryUnlocksNext_data();
    void generatedHighLevelDeliveryUnlocksNext();
    void textDraftsCollectionsAndRetry();
    void shopTransientErrorsAndPrompts();
    void shopDraftErrorDuringRetry_data();
    void shopDraftErrorDuringRetry();
    void sixCategoryTabsStayDarkInBothThemes();
    void abandonKeepsHistoryLayoutAndRetry();
    void palettePhraseListAndBatchActions();
    void deliveryFreezesPerTubePhrasesAndReplay();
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

void UiWalkthroughTest::historyPaginationJumpAndSwitchCancel() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.maxUnlockedLevel = 13;
    seeded.balance = 50;
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(120);
    QCOMPARE(window.session()->puzzle().level, 13);
    const std::vector<MoveRecord> route =
        referenceMoves(13, OrderType::Normal);
    QVERIFY(!route.empty());
    QVERIFY(window.session()->replayMoves({route.front()}));
    window.sortingPage()->refresh();
    window.sortingPage()->board()->refresh();

    clickButton(window, "historyButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    // Opening history focuses the page of the current order (page 3 here).
    QCOMPARE(window.deskPage()->currentPage(), 2);
    QCOMPARE(window.deskPage()->pageCount(), 3);
    QCOMPARE(labelText(window, "historyPageLabel"), QStringLiteral("第 3 / 3 页"));
    QVERIFY(findButton(window, "historyPrevButton")->isEnabled());
    QVERIFY(!findButton(window, "historyNextButton")->isEnabled());
    QVERIFY(findButton(window, "acceptLevel13") != nullptr);
    QVERIFY(findButton(window, "acceptLevel13")->text() == QStringLiteral("继续本关"));
    QVERIFY(findButton(window, "acceptLevel12") == nullptr);
    QVERIFY(findButton(window, "acceptLevel14") == nullptr);

    clickButton(window, "historyPrevButton");
    QCOMPARE(window.deskPage()->currentPage(), 1);
    QCOMPARE(labelText(window, "historyPageLabel"), QStringLiteral("第 2 / 3 页"));
    for (int level = 7; level <= 12; ++level) {
        auto* accept = findButton(
            window, QStringLiteral("acceptLevel%1").arg(level).toLatin1().constData());
        QVERIFY2(accept != nullptr, qPrintable(QString::number(level)));
        QCOMPARE(accept->parentWidget()->findChildren<QPushButton*>().size(), 1);
    }
    QVERIFY(findButton(window, "acceptLevel6") == nullptr);
    QVERIFY(findButton(window, "acceptLevel13") == nullptr);

    clickButton(window, "historyPrevButton");
    QCOMPARE(window.deskPage()->currentPage(), 0);
    QVERIFY(!findButton(window, "historyPrevButton")->isEnabled());
    QVERIFY(findButton(window, "historyNextButton")->isEnabled());
    for (int level = 1; level <= 6; ++level) {
        QVERIFY(findButton(
                    window,
                    QStringLiteral("acceptLevel%1").arg(level).toLatin1().constData()) !=
                nullptr);
    }

    auto* jump = window.findChild<QLineEdit*>(QStringLiteral("historyJumpEdit"));
    QVERIFY(jump != nullptr);
    jump->setText(QStringLiteral("9"));
    clickButton(window, "historyJumpButton");
    QCOMPARE(window.deskPage()->currentPage(), 1);
    QVERIFY(findButton(window, "acceptLevel9") != nullptr);
    QVERIFY(!isVisible(window, "deskMessage"));
    QVERIFY(jump->text().isEmpty());

    jump->setText(QStringLiteral("abc"));
    clickButton(window, "historyJumpButton");
    QCOMPARE(window.deskPage()->currentPage(), 1);
    QVERIFY(isVisible(window, "deskMessage"));
    QVERIFY(labelText(window, "deskMessage").contains(QStringLiteral("无效")));
    QCOMPARE(window.session()->puzzle().level, 13);
    QCOMPARE(window.session()->moveCount(), 1);

    jump->setText(QStringLiteral("14"));
    clickButton(window, "historyJumpButton");
    QCOMPARE(window.deskPage()->currentPage(), 1);
    QVERIFY(labelText(window, "deskMessage").contains(QStringLiteral("尚未开放")));

    jump->setText(QStringLiteral("0"));
    clickButton(window, "historyJumpButton");
    QCOMPARE(window.deskPage()->currentPage(), 1);
    QVERIFY(labelText(window, "deskMessage").contains(QStringLiteral("无效")));

    jump->setText(QStringLiteral("999999999999999999999"));
    clickButton(window, "historyJumpButton");
    QCOMPARE(window.deskPage()->currentPage(), 1);
    QVERIFY(labelText(window, "deskMessage").contains(QStringLiteral("无效")));

    jump->setText(QString::number(static_cast<qlonglong>(kMaxLevel) + 1));
    clickButton(window, "historyJumpButton");
    QCOMPARE(window.deskPage()->currentPage(), 1);
    QVERIFY(labelText(window, "deskMessage").contains(QStringLiteral("不存在")));

    jump->setText(QStringLiteral("4"));
    clickButton(window, "historyJumpButton");
    QCOMPARE(window.deskPage()->currentPage(), 0);
    clickButton(window, "acceptLevel4");
    QVERIFY(isVisible(window, "switchPrompt"));
    QVERIFY(labelText(window, "switchPromptLabel").contains(QStringLiteral("第 4 关")));
    clickButton(window, "cancelSwitchButton");
    QVERIFY(!isVisible(window, "switchPrompt"));
    QVERIFY(labelText(window, "deskMessage").contains(QStringLiteral("已取消")));
    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    QCOMPARE(window.session()->puzzle().level, 13);
    QCOMPARE(window.session()->moveCount(), 1);
    saveScreenshot(&window, QStringLiteral("28-history-pagination"));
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

void UiWalkthroughTest::legacyV2CompletionMarkerOpensFourth_data() {
    QTest::addColumn<bool>("finalCompleted");
    QTest::addColumn<int>("expectedLevel");
    QTest::newRow("third just unlocked") << false << 3;
    QTest::newRow("third delivered") << true << 4;
}

void UiWalkthroughTest::legacyV2CompletionMarkerOpensFourth() {
    QFETCH(bool, finalCompleted);
    QFETCH(int, expectedLevel);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray fixture = QStringLiteral(R"({
        "version": 2,
        "progress": {
            "balance": 30,
            "maxUnlockedLevel": 3,
            "finalLevelCompleted": %1,
            "ownedItems": ["workbench_lamp"],
            "equippedItems": ["workbench_lamp"]
        }
    })").arg(finalCompleted ? QStringLiteral("true") : QStringLiteral("false")).toUtf8();
    QCOMPARE(file.write(fixture), fixture.size());
    file.close();

    MainWindow window(std::make_unique<SaveStore>(path));
    window.show();
    QCOMPARE(window.progress().maxUnlockedLevel, expectedLevel);
    QCOMPARE(window.session()->puzzle().level, expectedLevel);
    QVERIFY(ownsItem(window.progress(), kLampItemId));
    QVERIFY(isEquipped(window.progress(), kLampItemId));
    QCOMPARE(window.progress().balance, 30);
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
        QCOMPARE(replay.shots[i].startMs, original.shots[i].startMs);
        QCOMPARE(replay.shots[i].effectSeed, original.shots[i].effectSeed);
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
    QVERIFY(!labelText(window, "deskMessage").contains(QStringLiteral("已放弃")));
    QVERIFY(!isVisible(window, "deskMessage"));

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
    auto* combo0 = window.findChild<QPushButton*>(QStringLiteral("shapeBadge0"));
    QVERIFY(combo0 != nullptr);
    QVERIFY(combo0->isVisible());
    QCOMPARE(combo0->parentWidget(), board);
    QCOMPARE(combo0->geometry(), board->shapeSelectorRect(0));
    QCOMPARE(combo0->property("shape").toInt(), static_cast<int>(FireworkShape::Star));
    combo0->click();
    auto* palette = combo0->findChild<QFrame*>("shapePalette");
    QVERIFY(palette);
    QCOMPARE(palette->findChildren<QPushButton*>(QRegularExpression("^choice")).size(), 3);
    QVERIFY(palette->findChild<QPushButton*>("choice2")->isChecked());
    palette->close();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(window.session()->tubeShape(0), FireworkShape::Default);
    QCOMPARE(board->geometry(), initialBoard);
    QCOMPARE(board->tubeCenter(0), initialTube);
    QVERIFY(!combo0->icon().isNull());
    chooseShape(combo0, FireworkShape::Star);
    QTest::qWait(60);

    clickTube(window, 2);
    clickTube(window, 1);
    QTest::qWait(700);
    auto* combo1 = window.findChild<QPushButton*>(QStringLiteral("shapeBadge1"));
    QVERIFY(combo1 != nullptr);
    QCOMPARE(board->geometry(), initialBoard);
    clickButton(window, "sortingShopButton");
    clickButton(window, "toggleStarButton");
    clickButton(window, "shopBackButton");
    combo0 = window.findChild<QPushButton*>(QStringLiteral("shapeBadge0"));
    combo1 = window.findChild<QPushButton*>(QStringLiteral("shapeBadge1"));
    QVERIFY(combo0 != nullptr && combo1 != nullptr);
    QCOMPARE(combo0->property("shape").toInt(), static_cast<int>(FireworkShape::Star));
    QCOMPARE(combo1->property("shape").toInt(), static_cast<int>(FireworkShape::Circle));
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
    auto* redCombo = window.findChild<QPushButton*>(QStringLiteral("shapeBadge0"));
    QVERIFY(redCombo != nullptr);
    chooseShape(redCombo, FireworkShape::Star);
    QTest::qWait(60);

    clickTube(window, 2);
    clickTube(window, 1);
    QTest::qWait(700);
    auto* blueCombo = window.findChild<QPushButton*>(QStringLiteral("shapeBadge1"));
    QVERIFY(blueCombo != nullptr);
    chooseShape(blueCombo, FireworkShape::Text);
    QTest::qWait(60);
    QCOMPARE(static_cast<int>(window.session()->tubeShapes().size()), 2);

    clickButton(window, "undoButton");
    QTest::qWait(120);
    // The undone blue firework loses its override; the red one keeps its own.
    QVERIFY(window.findChild<QPushButton*>(QStringLiteral("shapeBadge1")) == nullptr);
    auto* remaining = window.findChild<QPushButton*>(QStringLiteral("shapeBadge0"));
    QVERIFY(remaining != nullptr);
    QCOMPARE(remaining->property("shape").toInt(),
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
            auto* combo = board->findChild<QPushButton*>(QStringLiteral("shapeBadge%1").arg(tube));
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
    auto* tabs = window.findChild<QTabBar*>("shopCategories");
    QVERIFY(tabs && tabs->count() == 6);
    for (int i = 0; i < 6; ++i) {
        tabs->setCurrentIndex(i);
        int visible = 0;
        auto* grid = shopScroll->widget()->layout();
        for (int j = 0; j < grid->count(); ++j)
            visible += grid->itemAt(j)->widget()->isVisible();
        QCOMPARE(visible, 2);
    }
    shopScroll->setMaximumHeight(215);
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
    QCOMPARE(originalCards.size(), std::size_t(12));
    const int scrollPosition = shopScroll->verticalScrollBar()->value();
    QVERIFY(scrollPosition > 0);
    const auto verifyGrid = [&]() {
        QCOMPARE(tabs->currentIndex(), 5);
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
    QVERIFY(labelText(window, "shopSaveError").contains(QStringLiteral("购买未保存")));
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
    QVERIFY(ownsTextPhrase(window.progress(), kTextItemId, "新年"));
    QVERIFY(edit->isEnabled());
    QCOMPARE(edit->text(), QStringLiteral("新年"));
    QVERIFY(labelText(window, "customTextsLabel").contains(QStringLiteral("新年")));
    saveScreenshot(&window, QStringLiteral("16-custom-text-bought"));

    clickButton(window, "shopBackButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    solveLevelOne(window);
    auto* combo0 = window.findChild<QPushButton*>(QStringLiteral("shapeBadge0"));
    QVERIFY(combo0 != nullptr);
    combo0->click();
    auto* textOption = combo0->findChild<QPushButton*>("choice3");
    QVERIFY(textOption && textOption->text().contains("新年"));
    combo0->findChild<QFrame*>("shapePalette")->close();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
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
    auto* greenCombo = window.findChild<QPushButton*>(
        QStringLiteral("shapeBadge%1").arg(greenTube));
    QVERIFY(greenCombo != nullptr);
    QVERIFY(!greenCombo->icon().isNull());
    QVERIFY(ownsTextPhrase(window.progress(), kTextItemId, "新年"));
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
        auto* combo = window.findChild<QPushButton*>(
            QStringLiteral("shapeBadge%1").arg(tube));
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
    QCOMPARE(QString::fromStdString(
                 restored.sortingPage()->loadout().phrasesFor(kTextItemId).front()),
             QStringLiteral("烟花"));
    saveScreenshot(&restored, QStringLiteral("19-resumed-run"));

    reloadedClock.advance(1000);
    QTest::qWait(220);
    QCOMPARE(restored.session()->elapsedMs(), 4000);

    clickButton(restored, "undoButton");
    QCOMPARE(restored.session()->moveCount(), 3);
    QCOMPARE(restored.session()->tubeShape(greenTube), FireworkShape::Star);
}

void UiWalkthroughTest::generatedRunRestoresAfterRestart() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    seedSave(path, gearedProgress(4));

    const std::vector<std::string>& route =
        referenceRoute(4, OrderType::Normal);
    std::vector<std::string> prefix;
    {
        const std::optional<Puzzle> puzzle = makePuzzle(4, OrderType::Normal);
        QVERIFY(puzzle.has_value());
        SortingSession probe(*puzzle, ChallengeOptions{false, true});
        for (const std::string& step : route) {
            QVERIFY(replayRoute(probe, {step}));
            prefix.push_back(step);
            if (!probe.completionOrder().empty()) {
                break;
            }
        }
    }
    QVERIFY(!prefix.empty());
    QVERIFY(prefix.size() < route.size());

    RunSnapshot before;
    FakeClock clock;
    {
        MainWindow window(std::make_unique<SaveStore>(path), clock.function());
        window.resize(1180, 820);
        window.show();
        QTest::qWait(150);
        QCOMPARE(window.session()->puzzle().level, 4);
        QCOMPARE(window.session()->puzzle().colorCount, 4);
        setChallenge(window, "timedChallengeCheck", true);
        setChallenge(window, "orderChallengeCheck", true);

        replayViaUi(window, prefix, 0);
        QCOMPARE(window.session()->completionOrder().size(), std::size_t(1));
        clock.advance(3000);
        QTest::qWait(220);
        const int completedTube =
            window.session()->completedTubeFor(window.session()->completionOrder().front());
        QVERIFY(completedTube >= 0);
        auto* combo = window.findChild<QPushButton*>(
            QStringLiteral("shapeBadge%1").arg(completedTube));
        QVERIFY(combo != nullptr);
        chooseShape(combo, FireworkShape::Text);
        QTest::qWait(100);
        QCOMPARE(window.session()->tubeShape(completedTube), FireworkShape::Text);

        replayViaUi(window, {route[prefix.size()]}, 0);
        QVERIFY(window.session()->moveCount() >= static_cast<int>(prefix.size()) + 1);
        before = window.session()->snapshot();
        QVERIFY(before.challenges.timed);
        QVERIFY(before.challenges.ordered);
        QVERIFY(before.locked);
        QCOMPARE(before.elapsedMs, 3000);
        window.close();
        QTest::qWait(80);
    }

    FakeClock reloadedClock;
    MainWindow restored(std::make_unique<SaveStore>(path), reloadedClock.function());
    restored.resize(1180, 820);
    restored.show();
    QTest::qWait(150);
    QCOMPARE(restored.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(restored.session()->puzzle().level, 4);
    QCOMPARE(restored.session()->puzzle().colorCount, 4);
    QVERIFY(restored.session()->snapshot() == before);
    QVERIFY(restored.session()->challengesLocked());
    QVERIFY(restored.session()->timerRunning());
    QVERIFY(restored.session()->canUndo());
    const int firstTube = restored.session()->completedTubeFor(
        restored.session()->completionOrder().front());
    QVERIFY(firstTube >= 0);
    QCOMPARE(restored.session()->tubeShape(firstTube), FireworkShape::Text);

    reloadedClock.advance(1000);
    QTest::qWait(220);
    QCOMPARE(restored.session()->elapsedMs(), before.elapsedMs + 1000);

    const int movesBeforeUndo = restored.session()->moveCount();
    clickButton(restored, "undoButton");
    QCOMPARE(restored.session()->moveCount(), movesBeforeUndo - 1);
    QCOMPARE(restored.session()->tubeShape(firstTube), FireworkShape::Text);
    QVERIFY(restored.session()->challenges().timed);
    QVERIFY(restored.session()->challenges().ordered);

    clickButton(restored, "restartButton");
    QCOMPARE(restored.session()->moveCount(), 0);
    QVERIFY(restored.session()->completionOrder().empty());
    QCOMPARE(restored.session()->elapsedMs(), 0);
    QVERIFY(!restored.session()->challengesLocked());
    QVERIFY(restored.session()->challenges().timed);
    QVERIFY(restored.session()->challenges().ordered);
    QVERIFY(restored.session()->tubeShapes().empty());
    saveScreenshot(&restored, QStringLiteral("29-generated-run-restart"));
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
    QTest::addColumn<bool>("letter");
    QTest::newRow("night sky") << false << false;
    QTest::newRow("lake") << true << false;
    QTest::newRow("letter") << true << true;
}

void UiWalkthroughTest::showClearsCanvasAfterDeliveryAndReplay() {
    QFETCH(bool, lakeside);
    QFETCH(bool, letter);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    seedSave(path, lakeside ? gearedProgress() : newProgress());
    MainWindow window(std::make_unique<SaveStore>(path));
    window.show();
    const QString phrase = QStringLiteral("夏夜烟花寄语");
    if (letter) {
        clickButton(window, "sortingShopButton");
        window.findChild<QTabBar*>("shopCategories")->setCurrentIndex(5);
        auto* edit = window.findChild<QLineEdit*>("letterTextEdit");
        QVERIFY(edit);
        QTRY_VERIFY(edit->isVisible() && edit->isEnabled());
        edit->setText(phrase);
        QCOMPARE(edit->text(), phrase);
        QVERIFY(hasDisplayableTextOutline(phrase));
        clickButton(window, "buyLetterButton");
        QVERIFY2(isVisible(window, "confirmTextPurchaseButton"),
                 qPrintable(labelText(window, "shopMessage")));
        clickButton(window, "confirmTextPurchaseButton");
        QVERIFY2(ownsItem(window.progress(), kLetterItemId),
                 qPrintable(labelText(window, "shopMessage")));
        QVERIFY(ownsTextPhrase(window.progress(), kLetterItemId,
                               phrase.toStdString()));
        clickButton(window, "shopBackButton");
    }
    solveLevelOne(window);
    if (letter) {
        auto* badge = window.findChild<QPushButton*>("shapeBadge0");
        QVERIFY(badge);
        chooseShape(badge, FireworkShape::Letter);
    }
    auto* canvas = window.settlementPage()->fireworks();
    auto checkLetter = [&] {
        const auto& shot = canvas->arrangement().shots.front();
        QCOMPARE(shot.shape, FireworkShape::Letter);
        QCOMPARE(shot.text, phrase);
        const auto geometry = canvas->geometryAt(0);
        const auto targets = buildTargets(shot, geometry);
        QVERIFY(!targets.textPath.isEmpty());
        auto reference = targets;
        reference.points.clear();
        for (int age : {320, 550, 1220, 1800, 2200}) {
            const qreal progress = shot.progress(age);
            auto render = [&](const BurstTargets& burst) {
                QImage frame(canvas->size(), QImage::Format_ARGB32_Premultiplied);
                frame.fill(Qt::black);
                QPainter painter(&frame);
                paintBurst(painter, geometry, shot, burst, progress);
                paintReflection(painter, geometry, shot, burst, progress);
                painter.end();
                return frame;
            };
            QCOMPARE(render(reference), render(BurstTargets{}));
            QVERIFY(render(targets) != render(reference));
        }
    };
    QSignalSpy finished(canvas, &FireworksWidget::sequenceFinished);
    QSignalSpy started(canvas, &FireworksWidget::burstStarted);
    clickButton(window, "deliverButton");
    QVERIFY(canvas->isPlaying());
    QCOMPARE(canvas->lakeside(), lakeside);
    if (letter) checkLetter();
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
    if (letter) checkLetter();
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
        {4, OrderType::Normal, ChallengeOptions{true, false},
         referenceRoute(4, OrderType::Normal),
         challengeTimeLimitSeconds(4, ChallengeOptions{true, false})},
        {4, OrderType::Normal, ChallengeOptions{true, true},
         referenceRoute(4, OrderType::Normal),
         challengeTimeLimitSeconds(4, ChallengeOptions{true, true})},
        {11, OrderType::Normal, ChallengeOptions{true, false},
         referenceRoute(11, OrderType::Normal),
         challengeTimeLimitSeconds(11, ChallengeOptions{true, false})},
        {21, OrderType::Normal, ChallengeOptions{true, true},
         referenceRoute(21, OrderType::Normal),
         challengeTimeLimitSeconds(21, ChallengeOptions{true, true})},
        {31, OrderType::Normal, ChallengeOptions{true, false},
         referenceRoute(31, OrderType::Normal),
         challengeTimeLimitSeconds(31, ChallengeOptions{true, false})},
        {56, OrderType::Normal, ChallengeOptions{true, true},
         referenceRoute(56, OrderType::Normal),
         challengeTimeLimitSeconds(56, ChallengeOptions{true, true})},
    };

    for (const RouteMeasurement& measurement : measurements) {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("progress.json"));
        ProgressState seeded = newProgress();
        seeded.maxUnlockedLevel = std::max(3, measurement.level);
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
    QCOMPARE(window.progress().maxUnlockedLevel, 4);
    QCOMPARE(findButton(window, "settlementNextButton")->text(),
             QStringLiteral("接下一单 · 第 4 关"));
    saveScreenshot(&window, QStringLiteral("26-three-level-walkthrough"));

    clickButton(window, "settlementNextButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(window.session()->puzzle().level, 4);
    QCOMPARE(window.session()->puzzle().colorCount, 4);
    QCOMPARE(static_cast<int>(window.session()->puzzle().initialTubes.size()), 6);
    QVERIFY(window.session()->puzzle().offersOrderChallenge);
    QVERIFY(!window.session()->challenges().timed);
    QVERIFY(!window.session()->challenges().ordered);
    replayViaUi(window, referenceRoute(4, OrderType::Normal));
    QVERIFY(window.session()->isSolved());
    clickButton(window, "deliverButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, 120);
    QCOMPARE(window.progress().maxUnlockedLevel, 5);
    clickButton(window, "settlementDeskButton");
    QCOMPARE(labelText(window, "levelStatus4"), QStringLiteral("已通关 · 可重玩"));
    QVERIFY(findButton(window, "acceptLevel5") != nullptr);
    QVERIFY(findButton(window, "acceptLevel4") != nullptr);

    window.close();
    MainWindow restored(std::make_unique<SaveStore>(path));
    restored.show();
    clickButton(restored, "historyButton");
    QCOMPARE(restored.progress().balance, 120);
    QCOMPARE(restored.progress().maxUnlockedLevel, 5);
    QCOMPARE(labelText(restored, "levelStatus4"), QStringLiteral("已通关 · 可重玩"));
    QVERIFY(findButton(restored, "acceptLevel5") != nullptr);
}

void UiWalkthroughTest::thirdLevelOpensFourthGeneratedOrder() {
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
    QCOMPARE(window.progress().maxUnlockedLevel, 4);
    QCOMPARE(findButton(window, "settlementNextButton")->text(),
             QStringLiteral("接下一单 · 第 4 关"));

    clickButton(window, "settlementNextButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(window.session()->puzzle().level, 4);
    QCOMPARE(window.progress().maxUnlockedLevel, 4);
    QCOMPARE(window.session()->puzzle().colorCount, 4);
    QVERIFY(window.session()->puzzle().offersOrderChallenge);
    QVERIFY(window.session()->canChangeChallenges());
    QVERIFY(!window.session()->challenges().timed);
    QVERIFY(!window.session()->challenges().ordered);
    clickButton(window, "historyButton");
    QVERIFY(findButton(window, "acceptLevel4") != nullptr);
    QVERIFY(findButton(window, "acceptLevel5") == nullptr);
    QCOMPARE(labelText(window, "levelStatus4"), QStringLiteral("已开放"));
    QCOMPARE(findButton(window, "acceptLevel4")->text(), QStringLiteral("继续本关"));
}

void UiWalkthroughTest::tenTubeEightColorShowAndShapeControls() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = gearedProgress(56);
    seeded.maxUnlockedLevel = 56;
    seeded.equippedItems = {kWorkshopItemId, kLanternItemId, kPaperItemId};
    seeded.ownedItems.insert(seeded.equippedItems.begin(), seeded.equippedItems.end());
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(window.minimumSize());
    window.show();
    QTest::qWait(180);
    QCOMPARE(window.session()->puzzle().level, 56);
    QCOMPARE(levelColorCount(56), 8);
    QCOMPARE(window.session()->puzzle().colorCount, 8);
    QCOMPARE(static_cast<int>(window.session()->puzzle().initialTubes.size()), 10);
    const Puzzle& puzzle = window.session()->puzzle();
    auto* orderCheck =
        window.findChild<QCheckBox*>(QStringLiteral("orderChallengeCheck"));
    QVERIFY(orderCheck != nullptr);
    QVERIFY(orderCheck->isVisible());
    QVERIFY(orderCheck->text().contains(
        colorNameZh(puzzle.orderFirstColor) + QStringLiteral("第一")));
    QVERIFY(orderCheck->text().contains(
        colorNameZh(puzzle.orderLastColor) + QStringLiteral("最后")));
    setChallenge(window, "timedChallengeCheck", true);
    setChallenge(window, "orderChallengeCheck", true);

    std::set<Color> boardColors;
    for (const Tube& tube : window.session()->puzzle().initialTubes) {
        for (Color color : tube) {
            boardColors.insert(color);
        }
    }
    QCOMPARE(boardColors.size(), std::size_t(8));

    std::set<QString> names;
    std::set<QString> hexes;
    std::set<QRgb> rgb;
    for (int index = 0; index < kPlayableColorCount; ++index) {
        const Color color = static_cast<Color>(index);
        names.insert(colorNameZh(color));
        hexes.insert(colorHex(color));
        rgb.insert(ballColor(color).rgb());
    }
    QCOMPARE(names.size(), std::size_t(8));
    QCOMPARE(hexes.size(), std::size_t(8));
    QCOMPARE(rgb.size(), std::size_t(8));

    auto* board = window.sortingPage()->board();
    for (Color color : boardColors) {
        QVERIFY2(boardHasBallColor(board, color),
                 qPrintable(colorNameZh(color) + QStringLiteral(" missing from board")));
    }
    QPoint previousCenter;
    for (int tube = 0; tube < 10; ++tube) {
        const QPoint center = board->tubeCenter(tube);
        QVERIFY(board->rect().contains(center));
        if (tube > 0) {
            QVERIFY(center.x() > previousCenter.x());
        }
        previousCenter = center;
    }

    const std::vector<MoveRecord> moves =
        referenceMoves(56, OrderType::Normal);
    QVERIFY(!moves.empty());
    QVERIFY(window.session()->replayMoves(moves));
    QVERIFY(window.session()->isSolved());
    QCOMPARE(window.session()->completionOrder().size(), std::size_t(8));
    window.sortingPage()->refresh();
    board->refresh();
    QTest::qWait(80);

    auto* side = window.findChild<QScrollArea*>("sortingSideScroll");
    QVERIFY(side != nullptr);
    QCOMPARE(side->horizontalScrollBar()->maximum(), 0);
    for (const char* name : {"sortingTimerLabel", "preferenceStatusLabel"}) {
        auto* tip = window.findChild<QLabel*>(name);
        QVERIFY(tip != nullptr && tip->isVisible());
        QCOMPARE(tip->text(), QStringLiteral("已达成 · 小费 +¥10"));
        const QRect bounds(tip->mapTo(side->viewport(), QPoint()), tip->size());
        QVERIFY(side->viewport()->rect().contains(bounds));
    }

    auto* chips = window.findChild<QWidget*>("completionChips");
    QVERIFY(chips != nullptr);
    QPoint previousChip;
    for (int sequence = 1; sequence <= 8; ++sequence) {
        auto* chip = chips->findChild<QLabel*>(
            QStringLiteral("completionChip%1").arg(sequence));
        QVERIFY(chip != nullptr && chip->isVisible());
        const QPoint center = chip->geometry().center();
        if (sequence > 1 && sequence <= 5) {
            QCOMPARE(center.y(), previousChip.y());
            QVERIFY(center.x() > previousChip.x());
        } else if (sequence == 6) {
            QCOMPARE(center.x(), previousChip.x());
            QVERIFY(center.y() > previousChip.y());
        } else if (sequence > 6) {
            QCOMPARE(center.y(), previousChip.y());
            QVERIFY(center.x() < previousChip.x());
        }
        previousChip = center;
    }
    saveScreenshot(window.sortingPage(), QStringLiteral("31-eight-color-completion"));

    int completedTubes = 0;
    for (int tube = 0; tube < 10; ++tube) {
        if (!window.session()->isTubeComplete(tube)) {
            continue;
        }
        ++completedTubes;
        auto* combo = board->findChild<QPushButton*>(
            QStringLiteral("shapeBadge%1").arg(tube));
        QVERIFY(combo != nullptr);
        QVERIFY(combo->isVisible());
        QCOMPARE(combo->geometry(), board->shapeSelectorRect(tube));
        QVERIFY(board->rect().contains(combo->geometry()));
        QVERIFY(combo->geometry().bottom() < board->tubeCenter(tube).y());
    }
    QCOMPARE(completedTubes, 8);

    const int firstTube =
        window.session()->completedTubeFor(window.session()->completionOrder().front());
    QVERIFY(firstTube >= 0);
    auto* firstCombo = board->findChild<QPushButton*>(
        QStringLiteral("shapeBadge%1").arg(firstTube));
    QVERIFY(firstCombo != nullptr);
    saveScreenshot(&window, "workshop");
    clickTube(window, firstTube);
    auto* palette = firstCombo->findChild<QFrame*>("shapePalette");
    QVERIFY(palette && palette->isVisible());
    auto* choice = palette->findChild<QPushButton*>("choice2");
    QVERIFY(choice);
    QEnterEvent hover(choice->rect().center(), {}, {});
    QApplication::sendEvent(choice, &hover);
    QTest::qWait(380);
    QVERIFY(palette->findChild<FireworksWidget*>()->isPlaying());
    saveScreenshot(palette, "trial");
    palette->findChild<QCheckBox*>("applyAll")->setChecked(true);
    choice->click();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(window.session()->tubeShapes().size(), std::size_t(8));
    for (const auto& entry : window.session()->tubeShapes()) QCOMPARE(entry.second, FireworkShape::Star);
    firstCombo->click();
    firstCombo->findChild<QPushButton*>("shuffle")->click();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    for (const auto& entry : window.session()->tubeShapes())
        QVERIFY(entry.second == FireworkShape::Star || entry.second == FireworkShape::Text ||
                entry.second == FireworkShape::Circle);
    firstCombo->click();
    firstCombo->findChild<QPushButton*>("followDefault")->click();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(window.session()->tubeShape(firstTube), FireworkShape::Default);
    chooseShape(firstCombo, FireworkShape::Text);
    QTest::qWait(60);
    QCOMPARE(window.session()->tubeShape(firstTube), FireworkShape::Text);

    clickButton(window, "deliverButton");
    QTest::qWait(350);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, 250);
    QCOMPARE(window.progress().maxUnlockedLevel, 57);
    const ShowArrangement& arrangement = window.settlementPage()->arrangement();
    QCOMPARE(arrangement.shots.size(), std::size_t(8));
    std::set<Color> showColors;
    for (const FireworkShot& shot : arrangement.shots) {
        showColors.insert(shot.color);
    }
    QCOMPARE(showColors.size(), std::size_t(8));
    QCOMPARE(arrangement.shots.front().shape, FireworkShape::Text);
    auto* arrangementChips = window.findChild<QWidget*>("settlementChips");
    QVERIFY(arrangementChips != nullptr);
    for (int sequence = 1; sequence <= 8; ++sequence) {
        auto* chip = arrangementChips->findChild<QLabel*>(
            QStringLiteral("settlementChip%1").arg(sequence));
        QVERIFY(chip != nullptr && chip->isVisible());
        QVERIFY(arrangementChips->rect().contains(chip->geometry()));
        QVERIFY(chip->width() >= chip->sizeHint().width());
        const FireworkShot& shot = arrangement.shots[static_cast<std::size_t>(sequence - 1)];
        QCOMPARE(chip->text(), QStringLiteral("%1 %2 · %3")
                                   .arg(sequence)
                                   .arg(colorNameZh(shot.color), shapeName(shot.shape)));
    }
    QVERIFY(window.settlementPage()->fireworks()->isPlaying());
    QCOMPARE(window.settlementPage()->fireworks()->burstCount(), 8);
    saveScreenshot(&window, QStringLiteral("30-ten-tube-eight-color-show"));
}

void UiWalkthroughTest::generatedHighLevelDeliveryUnlocksNext_data() {
    QTest::addColumn<int>("level");
    QTest::addColumn<int>("nextLevel");
    QTest::addColumn<qint64>("startingBalance");
    QTest::newRow("ordinary-high") << 1003 << 1004 << qint64{0};
    QTest::newRow("previous-cap") << 1000000 << 1000001 << qint64{0};
    QTest::newRow("representation-limit") << kMaxLevel << kMaxLevel << qint64{0};
    QTest::newRow("high-balance") << 71582789 << 71582790 << qint64{2147483640};
}

void UiWalkthroughTest::generatedHighLevelDeliveryUnlocksNext() {
    QFETCH(int, level);
    QFETCH(int, nextLevel);
    QFETCH(qint64, startingBalance);
    const qint64 expectedBalance = startingBalance + 30;
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.maxUnlockedLevel = level;
    seeded.balance = startingBalance;
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(200);
    QCOMPARE(window.session()->puzzle().level, level);
    QCOMPARE(window.progress().maxUnlockedLevel, level);
    QVERIFY(!window.session()->challenges().timed);
    QVERIFY(!window.session()->challenges().ordered);
    const std::vector<MoveRecord> moves =
        referenceMoves(level, OrderType::Normal);
    QVERIFY(!moves.empty());
    QVERIFY(window.session()->replayMoves(moves));
    QVERIFY(window.session()->isSolved());
    window.sortingPage()->refresh();
    window.sortingPage()->board()->refresh();

    clickButton(window, "deliverButton");
    QTest::qWait(300);
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.progress().balance, expectedBalance);
    QCOMPARE(labelText(window, "settlementBalanceLabel"), money(expectedBalance));
    QCOMPARE(window.progress().maxUnlockedLevel, nextLevel);
    const auto saved = SaveStore(path).load();
    QVERIFY(saved.ok);
    QCOMPARE(saved.state.balance, expectedBalance);
    QCOMPARE(saved.state.maxUnlockedLevel, nextLevel);
    QCOMPARE(window.settlementPage()->arrangement().shots.size(),
             std::size_t(levelColorCount(level)));

    clickButtonInstantly(window, "deliverButton");
    clickButtonInstantly(window, "deliverButton");
    QTest::qWait(80);
    QCOMPARE(window.progress().balance, expectedBalance);

    const ShowArrangement delivered = window.settlementPage()->arrangement();
    clickButton(window, "settlementDeskButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    auto* jump = window.findChild<QLineEdit*>(QStringLiteral("historyJumpEdit"));
    QVERIFY(jump != nullptr);
    jump->setText(QStringLiteral("1"));
    clickButton(window, "historyJumpButton");
    QCOMPARE(window.deskPage()->currentPage(), 0);
    jump->setText(QString::number(nextLevel));
    clickButton(window, "historyJumpButton");
    QCOMPARE(window.deskPage()->currentPage(), (nextLevel - 1) / 6);
    const QByteArray entry = QStringLiteral("acceptLevel%1").arg(nextLevel).toLatin1();
    const auto* accept = findButton(window, entry.constData());
    QVERIFY(accept != nullptr && accept->isEnabled() && accept->isVisible());
    QVERIFY(!findButton(window, "historyNextButton")->isEnabled());
    QCOMPARE(window.session()->puzzle().level, level);
    QVERIFY(findButton(window, "deskBackButton")->text().contains(QStringLiteral("结算")));
    clickButton(window, "deskBackButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(window.settlementPage()->arrangement().shots.size(),
             delivered.shots.size());
    QCOMPARE(window.progress().balance, expectedBalance);
    clickButton(window, "settlementReplayButton");
    QTest::qWait(80);
    QVERIFY(window.settlementPage()->fireworks()->isPlaying());
    QCOMPARE(window.progress().balance, expectedBalance);

    clickButton(window, "settlementNextButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(window.session()->puzzle().level, nextLevel);
    QCOMPARE(window.progress().maxUnlockedLevel, nextLevel);

    MainWindow restored(std::make_unique<SaveStore>(path));
    QCOMPARE(restored.progress().maxUnlockedLevel, nextLevel);
    QCOMPARE(restored.progress().balance, expectedBalance);
    QCOMPARE(labelText(restored, "sortingBalance"), money(expectedBalance));
    QCOMPARE(restored.session()->puzzle().level, nextLevel);
    QCOMPARE(restored.session()->puzzle().initialTubes,
             window.session()->puzzle().initialTubes);
}

void UiWalkthroughTest::textDraftsCollectionsAndRetry() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.balance = 135;
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);
    clickButton(window, "sortingShopButton");
    auto* tabs = window.findChild<QTabBar*>(QStringLiteral("shopCategories"));
    QVERIFY(tabs != nullptr);
    tabs->setCurrentIndex(5);
    QTest::qWait(50);

    auto* customEdit =
        window.findChild<QLineEdit*>(QStringLiteral("customTextEdit"));
    auto* letterEdit =
        window.findChild<QLineEdit*>(QStringLiteral("letterTextEdit"));
    QVERIFY(customEdit != nullptr && letterEdit != nullptr);
    QVERIFY(customEdit->isEnabled());
    QVERIFY(letterEdit->isEnabled());

    customEdit->setText(QStringLiteral("新年"));
    clickButton(window, "previewTextButton");
    QTest::qWait(80);
    auto* preview =
        window.findChild<FireworksWidget*>(QStringLiteral("textPreviewWidget"));
    QVERIFY(preview != nullptr);
    QVERIFY(preview->isPlaying());
    QCOMPARE(preview->arrangement().shots.front().text, QStringLiteral("新年"));
    QCOMPARE(window.progress().balance, 135);
    QVERIFY(textPhrasesFor(window.progress(), kTextItemId).empty());

    clickButton(window, "buyTextButton");
    QVERIFY(isVisible(window, "textPurchasePrompt"));
    const QString prompt =
        labelText(window, "textPurchasePromptLabel");
    QVERIFY2(prompt.contains(QStringLiteral("定制文字烟花")),
             qPrintable(prompt));
    QVERIFY2(prompt.contains(QStringLiteral("新年")), qPrintable(prompt));
    QVERIFY2(prompt.contains(QStringLiteral("¥45")), qPrintable(prompt));
    clickButton(window, "cancelTextPurchaseButton");
    QVERIFY(!isVisible(window, "textPurchasePrompt"));
    QCOMPARE(window.progress().balance, 135);
    QVERIFY(!ownsItem(window.progress(), kTextItemId));
    QVERIFY(textPhrasesFor(window.progress(), kTextItemId).empty());

    // A failed save keeps the candidate pending; retrying twice still charges once.
    clickButton(window, "buyTextButton");
    QVERIFY(isVisible(window, "textPurchasePrompt"));
    window.saveStore()->setWriteFailureForTesting(true);
    clickButton(window, "confirmTextPurchaseButton");
    QTest::qWait(100);
    QCOMPARE(window.progress().balance, 135);
    QVERIFY(!ownsItem(window.progress(), kTextItemId));
    QVERIFY(textPhrasesFor(window.progress(), kTextItemId).empty());
    QVERIFY(isVisible(window, "shopRetryButton"));
    QVERIFY(labelText(window, "shopSaveError").contains(QStringLiteral("购买未保存")));

    clickButton(window, "shopRetryButton");
    QTest::qWait(80);
    QCOMPARE(window.progress().balance, 135);
    QVERIFY(!ownsItem(window.progress(), kTextItemId));
    QVERIFY(isVisible(window, "shopRetryButton"));

    window.saveStore()->setWriteFailureForTesting(false);
    clickButton(window, "shopRetryButton");
    QTest::qWait(150);
    QCOMPARE(window.progress().balance, 90);
    QVERIFY(ownsItem(window.progress(), kTextItemId));
    QVERIFY(isEquipped(window.progress(), kTextItemId));
    QVERIFY(textPhrasesFor(window.progress(), kTextItemId) ==
            std::vector<std::string>{"新年"});
    QVERIFY(!isVisible(window, "shopRetryButton"));
    QVERIFY(customEdit->isEnabled());
    QVERIFY(labelText(window, "customTextsLabel").contains(QStringLiteral("新年")));

    customEdit->setText(QStringLiteral("夏夜"));
    clickButton(window, "buyTextButton");
    QVERIFY(isVisible(window, "textPurchasePrompt"));
    clickButton(window, "confirmTextPurchaseButton");
    QTest::qWait(150);
    QCOMPARE(window.progress().balance, 45);
    QVERIFY(textPhrasesFor(window.progress(), kTextItemId) ==
            (std::vector<std::string>{"新年", "夏夜"}));
    QVERIFY(labelText(window, "customTextsLabel").contains(QStringLiteral("夏夜")));

    letterEdit->setText(QStringLiteral("新年"));
    clickButton(window, "buyLetterButton");
    QVERIFY(isVisible(window, "textPurchasePrompt"));
    QVERIFY(labelText(window, "textPurchasePromptLabel")
                .contains(QStringLiteral("花笺寄语")));
    clickButton(window, "confirmTextPurchaseButton");
    QTest::qWait(150);
    QCOMPARE(window.progress().balance, 0);
    QVERIFY(ownsItem(window.progress(), kLetterItemId));
    QVERIFY(isEquipped(window.progress(), kLetterItemId));
    QVERIFY(!isEquipped(window.progress(), kTextItemId));
    QVERIFY(textPhrasesFor(window.progress(), kLetterItemId) ==
            std::vector<std::string>{"新年"});
    QVERIFY(textPhrasesFor(window.progress(), kTextItemId) ==
            (std::vector<std::string>{"新年", "夏夜"}));
    QCOMPARE(labelText(window, "textStatusLabel"), QStringLiteral("已卸下"));
    QCOMPARE(labelText(window, "letterStatusLabel"), QStringLiteral("已装备"));
    QVERIFY(labelText(window, "letterTextsLabel").contains(QStringLiteral("新年")));

    // A collected phrase is reported before any balance check and stays free.
    customEdit->setText(QStringLiteral(" 新年 "));
    clickButton(window, "buyTextButton");
    QTest::qWait(60);
    QVERIFY(!isVisible(window, "textPurchasePrompt"));
    QVERIFY2(labelText(window, "shopMessage").contains(QStringLiteral("已收藏")),
             qPrintable(QStringLiteral("message=[%1] visible=%2")
                            .arg(labelText(window, "shopMessage"))
                            .arg(isVisible(window, "shopMessage"))));
    QCOMPARE(window.progress().balance, 0);
    QCOMPARE(textPhrasesFor(window.progress(), kTextItemId).size(), std::size_t(2));

    const SaveLoadResult loaded = SaveStore(path).load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state.balance, 0);
    QVERIFY(ownsTextPhrase(loaded.state, kTextItemId, "新年"));
    QVERIFY(ownsTextPhrase(loaded.state, kTextItemId, "夏夜"));
    QVERIFY(ownsTextPhrase(loaded.state, kLetterItemId, "新年"));
    QVERIFY(loaded.run.has_value());

    window.close();
    QTest::qWait(100);
    MainWindow restored(std::make_unique<SaveStore>(path));
    restored.resize(1180, 820);
    restored.show();
    QTest::qWait(150);
    QCOMPARE(restored.progress().balance, 0);
    QVERIFY(restored.sortingPage()->loadout().textOwned);
    QVERIFY(restored.sortingPage()->loadout().letter);
    QCOMPARE(restored.sortingPage()->loadout().phrasesFor(kTextItemId).size(),
             std::size_t(2));
    QCOMPARE(restored.sortingPage()->loadout().phrasesFor(kLetterItemId).size(),
             std::size_t(1));
}

void UiWalkthroughTest::shopTransientErrorsAndPrompts() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.balance = 100;
    seeded.ownedItems = {kLampItemId};
    seeded.equippedItems = {kLampItemId};
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);
    clickButton(window, "sortingShopButton");
    auto* tabs = window.findChild<QTabBar*>(QStringLiteral("shopCategories"));
    QVERIFY(tabs != nullptr);
    tabs->setCurrentIndex(5);
    QTest::qWait(50);
    auto* customEdit =
        window.findChild<QLineEdit*>(QStringLiteral("customTextEdit"));
    auto* letterEdit =
        window.findChild<QLineEdit*>(QStringLiteral("letterTextEdit"));
    QVERIFY(customEdit != nullptr && letterEdit != nullptr);
    QVERIFY(customEdit->toolTip().isEmpty());
    QVERIFY(letterEdit->toolTip().isEmpty());
    QCOMPARE(customEdit->placeholderText(), QStringLiteral("1–6 字"));
    QCOMPARE(letterEdit->placeholderText(), QStringLiteral("1–6 字"));

    customEdit->setText(QStringLiteral("七彩烟花超长句"));
    clickButton(window, "buyTextButton");
    QVERIFY(isVisible(window, "shopMessage"));
    QVERIFY(labelText(window, "shopMessage").contains(QStringLiteral("最多 6")));
    customEdit->setFocus();
    QTest::keyClick(customEdit, Qt::Key_Backspace);
    QTest::qWait(60);
    QVERIFY(!isVisible(window, "shopMessage"));
    QVERIFY(labelText(window, "shopMessage").isEmpty());

    // Ordinary errors disappear on their own after three seconds.
    customEdit->setText(QStringLiteral("七彩烟花超长句"));
    clickButton(window, "buyTextButton");
    QVERIFY(isVisible(window, "shopMessage"));
    QTest::qWait(3200);
    QVERIFY(!isVisible(window, "shopMessage"));

    // Showing a confirmation prompt stops the old error timer; the prompt stays.
    customEdit->setText(QStringLiteral("七彩烟花超长句"));
    clickButton(window, "buyTextButton");
    QVERIFY(isVisible(window, "shopMessage"));
    customEdit->setText(QStringLiteral("通知"));
    clickButton(window, "buyTextButton");
    QVERIFY(isVisible(window, "textPurchasePrompt"));
    QTest::qWait(3200);
    QVERIFY(isVisible(window, "textPurchasePrompt"));
    clickButton(window, "cancelTextPurchaseButton");
    QVERIFY(!isVisible(window, "textPurchasePrompt"));

    // Starting from an ordinary error, a failed equip save must keep its retry
    // entry even after the old error's three seconds have elapsed.
    customEdit->setText(QStringLiteral("七彩烟花超长句"));
    clickButton(window, "buyTextButton");
    QVERIFY(isVisible(window, "shopMessage"));
    tabs->setCurrentIndex(0);
    QTest::qWait(20);
    window.saveStore()->setWriteFailureForTesting(true);
    clickButton(window, "toggleLampButton");
    QTest::qWait(100);
    QVERIFY(isVisible(window, "shopRetryButton"));
    QVERIFY(labelText(window, "shopSaveError").contains(QStringLiteral("换装未保存")));
    QTest::qWait(3200);
    QVERIFY(isVisible(window, "shopRetryButton"));
    QVERIFY(labelText(window, "shopSaveError").contains(QStringLiteral("换装未保存")));
    window.saveStore()->setWriteFailureForTesting(false);
    clickButton(window, "shopRetryButton");
    QTest::qWait(120);
    QVERIFY(!isVisible(window, "shopRetryButton"));
    QVERIFY(!isEquipped(window.progress(), kLampItemId));
}

void UiWalkthroughTest::shopDraftErrorDuringRetry_data() {
    QTest::addColumn<bool>("editDraft");
    QTest::newRow("clears-on-edit") << true;
    QTest::newRow("expires-without-edit") << false;
}

void UiWalkthroughTest::shopDraftErrorDuringRetry() {
    QFETCH(bool, editDraft);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.balance = 90;
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    clickButton(window, "sortingShopButton");
    auto* tabs = window.findChild<QTabBar*>(QStringLiteral("shopCategories"));
    QVERIFY(tabs != nullptr);
    tabs->setCurrentIndex(5);
    auto* draft = window.findChild<QLineEdit*>(QStringLiteral("customTextEdit"));
    auto* preview = window.findChild<FireworksWidget*>(QStringLiteral("textPreviewWidget"));
    auto* retry = findButton(window, "shopRetryButton");
    QVERIFY(draft != nullptr && preview != nullptr && retry != nullptr);

    draft->setText(QStringLiteral("新年"));
    clickButton(window, "buyTextButton");
    window.saveStore()->setWriteFailureForTesting(true);
    clickButton(window, "confirmTextPurchaseButton");
    QVERIFY(retry->isVisible() && retry->isEnabled());
    QCOMPARE(window.progress().balance, 90);
    const QString retryMessage = labelText(window, "shopSaveError");
    QVERIFY(retryMessage.contains(QStringLiteral("购买未保存")));

    draft->setText(QStringLiteral("七彩烟花超长短句"));
    clickButton(window, "buyTextButton");
    QVERIFY(isVisible(window, "shopMessage"));
    QVERIFY(labelText(window, "shopMessage").contains(QStringLiteral("最多 6")));
    QVERIFY(retry->isVisible() && retry->isEnabled());
    QVERIFY(isVisible(window, "shopSaveError"));
    QCOMPARE(labelText(window, "shopSaveError"), retryMessage);

    if (editDraft) {
        draft->setFocus();
        QTest::keyClick(draft, Qt::Key_Backspace);
        QVERIFY(!isVisible(window, "shopMessage"));
    } else {
        QTest::qWait(2700);
        QVERIFY(isVisible(window, "shopMessage"));
        QTRY_VERIFY_WITH_TIMEOUT(!isVisible(window, "shopMessage"), 700);
    }
    QVERIFY(retry->isVisible() && retry->isEnabled());
    QVERIFY(isVisible(window, "shopSaveError"));
    QCOMPARE(labelText(window, "shopSaveError"), retryMessage);

    window.saveStore()->setWriteFailureForTesting(false);
    clickButton(window, "shopRetryButton");
    QCOMPARE(window.progress().balance, 45);
    QCOMPARE(textPhrasesFor(window.progress(), kTextItemId),
             std::vector<std::string>{"新年"});
    QVERIFY(!retry->isVisible());
    QVERIFY(!isVisible(window, "shopSaveError"));
    QVERIFY(!isVisible(window, "shopMessage"));
    QVERIFY(preview->isPlaying());
    QCOMPARE(preview->arrangement().shots.front().text, QStringLiteral("新年"));
    const SaveLoadResult loaded = SaveStore(path).load();
    QVERIFY(loaded.ok);
    QCOMPARE(loaded.state, window.progress());
}

void UiWalkthroughTest::sixCategoryTabsStayDarkInBothThemes() {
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
    auto* tabs = window.findChild<QTabBar*>(QStringLiteral("shopCategories"));
    QVERIFY(tabs != nullptr);
    QCOMPARE(tabs->count(), 6);
    const QStringList expected = {QStringLiteral("灯饰"), QStringLiteral("工作台"),
                                  QStringLiteral("筒纸"), QStringLiteral("形状"),
                                  QStringLiteral("场景"), QStringLiteral("文字")};
    for (int index = 0; index < expected.size(); ++index) {
        QCOMPARE(tabs->tabText(index), expected[index]);
    }

    const auto darkRatio = [](const QImage& image) {
        int dark = 0;
        int total = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                const QColor color = image.pixelColor(x, y);
                if (color.alpha() < 128) {
                    continue;
                }
                ++total;
                const int brightest =
                    std::max({color.red(), color.green(), color.blue()});
                if (brightest < 120) {
                    ++dark;
                }
            }
        }
        return total == 0 ? 0.0 : static_cast<double>(dark) / total;
    };
    const QPalette original = window.palette();
    for (const bool light : {true, false}) {
        QPalette palette;
        palette.setColor(QPalette::Window,
                         light ? QColor(Qt::white) : QColor(24, 24, 24));
        palette.setColor(QPalette::WindowText,
                         light ? QColor(Qt::black) : QColor(Qt::white));
        palette.setColor(QPalette::Base,
                         light ? QColor(Qt::white) : QColor(32, 32, 32));
        palette.setColor(QPalette::Text, light ? Qt::black : Qt::white);
        palette.setColor(QPalette::Button, light ? QColor(235, 235, 235)
                                                 : QColor(40, 40, 40));
        palette.setColor(QPalette::ButtonText, light ? Qt::black : Qt::white);
        window.setPalette(palette);
        tabs->setCurrentIndex(5);
        QTest::qWait(80);
        saveScreenshot(&window,
                       light ? QStringLiteral("shop-tabs-light")
                             : QStringLiteral("shop-tabs-dark"));
        saveScreenshot(tabs,
                       light ? QStringLiteral("shop-tabs-bar-light")
                             : QStringLiteral("shop-tabs-bar-dark"));

        for (int selected = 0; selected < 6; ++selected) {
            tabs->setCurrentIndex(selected);
            QTest::qWait(30);
            for (int index = 0; index < 6; ++index) {
                const QRect rect = tabs->tabRect(index);
                const QImage image = tabs->grab(rect).toImage();
                QVERIFY2(darkRatio(image) > 0.5,
                         qPrintable(QStringLiteral("tab %1 selected %2 light %3")
                                        .arg(index)
                                        .arg(selected)
                                        .arg(light)));
            }
            const QRect selectedRect = tabs->tabRect(selected);
            const QImage selectedImage = tabs->grab(selectedRect).toImage();
            bool marker = false;
            for (int y = std::max(0, selectedImage.height() - 4);
                 y < selectedImage.height(); ++y) {
                for (int x = 0; x < selectedImage.width(); ++x) {
                    const QColor color = selectedImage.pixelColor(x, y);
                    if (color.red() > 190 && color.green() > 120 &&
                        color.blue() < 170 && color.red() > color.blue() + 40) {
                        marker = true;
                    }
                }
            }
            QVERIFY2(marker, qPrintable(QStringLiteral("selected marker %1")
                                            .arg(selected)));

            const QRect hoverRect = tabs->tabRect((selected + 1) % 6);
            QTest::mouseMove(tabs, hoverRect.center());
            QTest::qWait(30);
            QVERIFY2(darkRatio(tabs->grab(hoverRect).toImage()) > 0.5,
                     qPrintable(QStringLiteral("hover tab light %1").arg(light)));
        }
    }
    window.setPalette(original);
}

void UiWalkthroughTest::abandonKeepsHistoryLayoutAndRetry() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.maxUnlockedLevel = 6;
    RunSnapshot run;
    run.level = 1;
    run.type = OrderType::Normal;
    seedSave(path, seeded, run);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(1180, 820);
    window.show();
    QTest::qWait(150);
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QVERIFY(window.hasUnfinishedRun());

    clickButton(window, "historyButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    QVERIFY(!isVisible(window, "deskMessage"));
    clickButton(window, "deskBackButton");
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));

    clickButton(window, "abandonButton");
    QVERIFY(isVisible(window, "abandonPrompt"));
    clickButton(window, "abandonCancelButton");
    QVERIFY(!isVisible(window, "abandonPrompt"));
    QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
    QVERIFY(window.hasUnfinishedRun());
    QCOMPARE(window.progress().balance, seeded.balance);

    window.saveStore()->setWriteFailureForTesting(true);
    clickButton(window, "abandonButton");
    clickButton(window, "abandonConfirmButton");
    QTest::qWait(100);
    QCOMPARE(window.currentPageName(), QStringLiteral("deskPage"));
    QVERIFY(!window.hasUnfinishedRun());
    QCOMPARE(window.progress().balance, seeded.balance);
    QCOMPARE(window.progress().maxUnlockedLevel, seeded.maxUnlockedLevel);
    QVERIFY(!isVisible(window, "deskMessage"));
    QVERIFY(!labelText(window, "deskMessage").contains(QStringLiteral("已放弃")));
    QVERIFY(isVisible(window, "deskSaveError"));
    QVERIFY(findButton(window, "deskRetryButton")->isVisible());

    window.saveStore()->setWriteFailureForTesting(false);
    clickButton(window, "deskRetryButton");
    QTest::qWait(120);
    QVERIFY(!isVisible(window, "deskSaveError"));
    QVERIFY(!findButton(window, "deskRetryButton")->isVisible());
    QVERIFY(!isVisible(window, "deskMessage"));

    const QStringList historyNames = {
        QStringLiteral("historyScroll"), QStringLiteral("historyPrevButton"),
        QStringLiteral("historyNextButton"), QStringLiteral("historyPageLabel"),
        QStringLiteral("historyJumpEdit"), QStringLiteral("historyJumpButton"),
        QStringLiteral("acceptLevel1"), QStringLiteral("acceptLevel6")};
    const auto capture = [&historyNames](OrderDeskPage* page) {
        std::vector<QRect> rects;
        for (const QString& name : historyNames) {
            QWidget* widget = page->findChild<QWidget*>(name);
            if (widget == nullptr) {
                return std::vector<QRect>();
            }
            rects.push_back(
                QRect(widget->mapTo(page, QPoint(0, 0)), widget->size()));
        }
        return rects;
    };

    OrderDeskPage baseline;
    baseline.resize(window.deskPage()->size());
    baseline.setProgress(window.progress());
    baseline.setCurrentRun(0, false);
    baseline.show();
    QTest::qWait(120);
    const std::vector<QRect> expected = capture(&baseline);
    QCOMPARE(expected.size(), historyNames.size());
    const std::vector<QRect> actual = capture(window.deskPage());
    QCOMPARE(actual.size(), expected.size());
    for (int index = 0; index < expected.size(); ++index) {
        QVERIFY2(actual[index] == expected[index],
                 qPrintable(QStringLiteral("history widget %1 moved from %2,%3 %4x%5 to %6,%7 %8x%9")
                                .arg(historyNames[index])
                                .arg(expected[index].x())
                                .arg(expected[index].y())
                                .arg(expected[index].width())
                                .arg(expected[index].height())
                                .arg(actual[index].x())
                                .arg(actual[index].y())
                                .arg(actual[index].width())
                                .arg(actual[index].height())));
    }
    saveScreenshot(&window, QStringLiteral("33-abandon-history-layout"));
}

void UiWalkthroughTest::palettePhraseListAndBatchActions() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.maxUnlockedLevel = 3;
    seeded.balance = 0;
    seeded.ownedItems = {kStarItemId, kSakuraItemId, kTextItemId, kLetterItemId};
    seeded.equippedItems = {kStarItemId, kTextItemId};
    std::vector<std::string> phrases;
    for (int index = 1; index <= 20; ++index) {
        phrases.push_back(std::string("短句") + (index < 10 ? "0" : "") +
                          std::to_string(index));
    }
    seeded.textPhrases[kTextItemId] = phrases;
    seeded.textPhrases[kLetterItemId] = {"花火"};
    seedSave(path, seeded);

    MainWindow window(std::make_unique<SaveStore>(path));
    window.resize(window.minimumSize());
    window.show();
    QTest::qWait(150);
    QCOMPARE(window.session()->puzzle().level, 3);
    replayViaUi(window, referenceRoute(3, OrderType::Preference), 0);
    QTest::qWait(350);
    QVERIFY(window.session()->isSolved());

    std::vector<int> tubes;
    for (Color color : window.session()->completionOrder()) {
        const int tube = window.session()->completedTubeFor(color);
        QVERIFY(tube >= 0);
        tubes.push_back(tube);
    }
    QCOMPARE(tubes.size(), std::size_t(4));
    const auto process = []() {
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    };

    auto* firstBadge = window.findChild<QPushButton*>(
        QStringLiteral("shapeBadge%1").arg(tubes[0]));
    QVERIFY(firstBadge != nullptr);
    firstBadge->click();
    QTest::qWait(40);
    auto* palette = firstBadge->findChild<QFrame*>(QStringLiteral("shapePalette"));
    QVERIFY(palette != nullptr && palette->isVisible());
    QCOMPARE(palette->findChildren<QPushButton*>(
                 QRegularExpression("^choice\\d+$")).size(),
             5);
    QVERIFY(palette->findChild<QPushButton*>(QStringLiteral("choice2"))->isChecked());
    auto* phraseScroll =
        palette->findChild<QScrollArea*>(QStringLiteral("phraseScroll"));
    QVERIFY(phraseScroll != nullptr && !phraseScroll->isVisible());
    palette->findChild<QPushButton*>(QStringLiteral("paletteCancelButton"))->click();
    process();
    QCOMPARE(window.session()->tubeShape(tubes[0]), FireworkShape::Default);

    firstBadge->click();
    QTest::qWait(40);
    palette = firstBadge->findChild<QFrame*>(QStringLiteral("shapePalette"));
    QVERIFY(palette != nullptr);
    palette->findChild<QPushButton*>(QStringLiteral("choice3"))->click();
    QTest::qWait(50);
    phraseScroll =
        palette->findChild<QScrollArea*>(QStringLiteral("phraseScroll"));
    QVERIFY(phraseScroll != nullptr && phraseScroll->isVisible());
    QCOMPARE(palette->findChildren<QPushButton*>(
                 QRegularExpression("^phraseButton\\d+$")).size(),
             20);
    QVERIFY(phraseScroll->verticalScrollBar()->maximum() > 0);
    QVERIFY(palette->height() <= window.height());
    QVERIFY(palette->width() <= window.width());
    palette->findChild<QPushButton*>(QStringLiteral("phraseButton2"))->click();
    process();
    QTest::qWait(40);
    QCOMPARE(window.session()->tubeShape(tubes[0]), FireworkShape::Text);
    QCOMPARE(window.session()->tubeText(tubes[0]), std::string("短句03"));

    firstBadge->click();
    QTest::qWait(40);
    palette = firstBadge->findChild<QFrame*>(QStringLiteral("shapePalette"));
    QVERIFY(palette != nullptr);
    QVERIFY(palette->findChild<QPushButton*>(QStringLiteral("choice3"))->isChecked());
    phraseScroll =
        palette->findChild<QScrollArea*>(QStringLiteral("phraseScroll"));
    QVERIFY(phraseScroll != nullptr && phraseScroll->isVisible());
    QVERIFY(palette->findChild<QPushButton*>(QStringLiteral("phraseButton2"))->isChecked());

    auto* hoverTarget =
        palette->findChild<QPushButton*>(QStringLiteral("phraseButton5"));
    QVERIFY(hoverTarget != nullptr);
    const QString hoverPhrase = QString::fromStdString(phrases[5]);
    QEnterEvent hover(hoverTarget->rect().center(), {}, {});
    QApplication::sendEvent(hoverTarget, &hover);
    QTest::qWait(80);
    auto* preview = palette->findChild<FireworksWidget*>();
    QVERIFY(preview != nullptr && preview->isPlaying());
    QCOMPARE(preview->arrangement().shots.front().text, hoverPhrase);
    QCOMPARE(preview->arrangement().shots.front().color,
             window.session()->tubes()[tubes[0]].front());
    palette->findChild<QPushButton*>(QStringLiteral("paletteCancelButton"))->click();
    process();
    QCOMPARE(window.session()->tubeShape(tubes[0]), FireworkShape::Text);
    QCOMPARE(window.session()->tubeText(tubes[0]), std::string("短句03"));

    // A single-tube selection leaves every other finished tube untouched.
    auto* secondBadge = window.findChild<QPushButton*>(
        QStringLiteral("shapeBadge%1").arg(tubes[1]));
    QVERIFY(secondBadge != nullptr);
    secondBadge->click();
    QTest::qWait(40);
    palette = secondBadge->findChild<QFrame*>(QStringLiteral("shapePalette"));
    QVERIFY(palette != nullptr);
    palette->findChild<QPushButton*>(QStringLiteral("choice5"))->click();
    QTest::qWait(40);
    auto* letterPhrase =
        palette->findChild<QPushButton*>(QStringLiteral("phraseButton0"));
    QVERIFY(letterPhrase != nullptr);
    QCOMPARE(letterPhrase->text(), QStringLiteral("花火"));
    letterPhrase->click();
    process();
    QTest::qWait(40);
    QCOMPARE(window.session()->tubeShape(tubes[1]), FireworkShape::Letter);
    QCOMPARE(window.session()->tubeText(tubes[1]), std::string("花火"));
    QCOMPARE(window.session()->tubeShape(tubes[0]), FireworkShape::Text);
    QCOMPARE(window.session()->tubeText(tubes[0]), std::string("短句03"));
    QCOMPARE(window.session()->tubeShape(tubes[2]), FireworkShape::Default);

    // Apply one style and phrase to all finished tubes.
    auto* thirdBadge = window.findChild<QPushButton*>(
        QStringLiteral("shapeBadge%1").arg(tubes[2]));
    QVERIFY(thirdBadge != nullptr);
    thirdBadge->click();
    QTest::qWait(40);
    palette = thirdBadge->findChild<QFrame*>(QStringLiteral("shapePalette"));
    QVERIFY(palette != nullptr);
    auto* applyAll = palette->findChild<QCheckBox*>(QStringLiteral("applyAll"));
    QVERIFY(applyAll != nullptr);
    applyAll->setChecked(true);
    palette->findChild<QPushButton*>(QStringLiteral("choice3"))->click();
    QTest::qWait(40);
    QPushButton* seventh = nullptr;
    for (QPushButton* button :
         palette->findChildren<QPushButton*>(
             QRegularExpression("^phraseButton\\d+$"))) {
        if (button->text() == QStringLiteral("短句07")) {
            seventh = button;
        }
    }
    QVERIFY(seventh != nullptr);
    seventh->click();
    process();
    QTest::qWait(40);
    QCOMPARE(window.session()->tubeShapes().size(), std::size_t(4));
    for (int tube : tubes) {
        QCOMPARE(window.session()->tubeShape(tube), FireworkShape::Text);
        QCOMPARE(window.session()->tubeText(tube), std::string("短句07"));
    }

    // Random mixes pick valid styles; a text style uses only its own phrases.
    firstBadge = window.findChild<QPushButton*>(
        QStringLiteral("shapeBadge%1").arg(tubes[0]));
    for (int round = 0; round < 8; ++round) {
        firstBadge->click();
        QTest::qWait(30);
        palette = firstBadge->findChild<QFrame*>(QStringLiteral("shapePalette"));
        QVERIFY(palette != nullptr);
        palette->findChild<QPushButton*>(QStringLiteral("shuffle"))->click();
        process();
        QTest::qWait(30);
        QCOMPARE(window.session()->tubeShapes().size(), std::size_t(4));
        for (int tube : tubes) {
            const FireworkShape shape = window.session()->tubeShape(tube);
            QVERIFY2(shape == FireworkShape::Circle ||
                         shape == FireworkShape::Star ||
                         shape == FireworkShape::Sakura ||
                         shape == FireworkShape::Text ||
                         shape == FireworkShape::Letter,
                     qPrintable(shapeName(shape)));
            const std::string text = window.session()->tubeText(tube);
            if (shape == FireworkShape::Text) {
                QVERIFY(std::find(textPhrasesFor(seeded, kTextItemId).begin(),
                                  textPhrasesFor(seeded, kTextItemId).end(),
                                  text) !=
                        textPhrasesFor(seeded, kTextItemId).end());
            } else if (shape == FireworkShape::Letter) {
                QCOMPARE(text, std::string("花火"));
            } else {
                QVERIFY(text.empty());
            }
        }
    }
    saveScreenshot(&window, QStringLiteral("34-phrase-palettes"));
}

void UiWalkthroughTest::deliveryFreezesPerTubePhrasesAndReplay() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("progress.json"));
    ProgressState seeded = newProgress();
    seeded.balance = 45;
    seeded.maxUnlockedLevel = 1;
    seeded.ownedItems = {kLetterItemId};
    seeded.equippedItems = {kLetterItemId};
    seeded.textPhrases[kLetterItemId] = {"新年", "夏夜"};
    seedSave(path, seeded);

    {
        MainWindow window(std::make_unique<SaveStore>(path));
        window.resize(1180, 820);
        window.show();
        QTest::qWait(150);
        solveLevelOne(window);
        const int redTube =
            window.session()->completedTubeFor(Color::Red);
        const int blueTube =
            window.session()->completedTubeFor(Color::Blue);
        QVERIFY(redTube >= 0 && blueTube >= 0);
        auto* redBadge = window.findChild<QPushButton*>(
            QStringLiteral("shapeBadge%1").arg(redTube));
        auto* blueBadge = window.findChild<QPushButton*>(
            QStringLiteral("shapeBadge%1").arg(blueTube));
        QVERIFY(redBadge != nullptr && blueBadge != nullptr);
        chooseShape(redBadge, FireworkShape::Letter, QStringLiteral("新年"));
        chooseShape(blueBadge, FireworkShape::Letter, QStringLiteral("夏夜"));
        QCOMPARE(window.session()->tubeText(redTube), std::string("新年"));
        QCOMPARE(window.session()->tubeText(blueTube), std::string("夏夜"));

        clickButton(window, "sortingShopButton");
        auto* tabs =
            window.findChild<QTabBar*>(QStringLiteral("shopCategories"));
        QVERIFY(tabs != nullptr);
        tabs->setCurrentIndex(5);
        QTest::qWait(50);
        auto* edit =
            window.findChild<QLineEdit*>(QStringLiteral("letterTextEdit"));
        QVERIFY(edit != nullptr && edit->isEnabled());
        edit->setText(QStringLiteral("花火"));
        clickButton(window, "buyLetterButton");
        QVERIFY(isVisible(window, "textPurchasePrompt"));
        window.saveStore()->setWriteFailureForTesting(true);
        clickButton(window, "confirmTextPurchaseButton");
        QTest::qWait(100);
        QCOMPARE(window.progress().balance, 45);
        QVERIFY(textPhrasesFor(window.progress(), kLetterItemId) ==
                (std::vector<std::string>{"新年", "夏夜"}));
        QVERIFY(isVisible(window, "shopRetryButton"));
        QCOMPARE(window.session()->tubeShape(redTube), FireworkShape::Letter);
        QCOMPARE(window.session()->tubeShape(blueTube), FireworkShape::Letter);
        QCOMPARE(window.session()->tubeText(redTube), std::string("新年"));
        QCOMPARE(window.session()->tubeText(blueTube), std::string("夏夜"));
        window.saveStore()->setWriteFailureForTesting(false);
        clickButton(window, "shopRetryButton");
        QTest::qWait(150);
        QCOMPARE(window.progress().balance, 0);
        QVERIFY(textPhrasesFor(window.progress(), kLetterItemId) ==
                (std::vector<std::string>{"新年", "夏夜", "花火"}));
        QCOMPARE(window.session()->tubeShape(redTube), FireworkShape::Letter);
        QCOMPARE(window.session()->tubeShape(blueTube), FireworkShape::Letter);
        QCOMPARE(window.session()->tubeText(redTube), std::string("新年"));
        QCOMPARE(window.session()->tubeText(blueTube), std::string("夏夜"));
        clickButton(window, "shopBackButton");
        QCOMPARE(window.currentPageName(), QStringLiteral("sortingPage"));
        window.close();
        QTest::qWait(100);
    }

    MainWindow restored(std::make_unique<SaveStore>(path));
    restored.resize(1180, 820);
    restored.show();
    QTest::qWait(150);
    QCOMPARE(restored.currentPageName(), QStringLiteral("sortingPage"));
    QCOMPARE(restored.session()->puzzle().level, 1);
    QVERIFY(restored.session()->isSolved());
    const int redTube = restored.session()->completedTubeFor(Color::Red);
    const int blueTube = restored.session()->completedTubeFor(Color::Blue);
    QVERIFY(redTube >= 0 && blueTube >= 0);
    QCOMPARE(restored.session()->tubeShape(redTube), FireworkShape::Letter);
    QCOMPARE(restored.session()->tubeShape(blueTube), FireworkShape::Letter);
    QCOMPARE(restored.session()->tubeText(redTube), std::string("新年"));
    QCOMPARE(restored.session()->tubeText(blueTube), std::string("夏夜"));
    QCOMPARE(restored.progress().balance, 0);
    QVERIFY(ownsTextPhrase(restored.progress(), kLetterItemId, "花火"));

    auto* redBadge = restored.findChild<QPushButton*>(
        QStringLiteral("shapeBadge%1").arg(redTube));
    QVERIFY(redBadge != nullptr);
    redBadge->click();
    QTest::qWait(40);
    auto* palette = redBadge->findChild<QFrame*>(QStringLiteral("shapePalette"));
    QVERIFY(palette != nullptr);
    auto* letterChoice =
        palette->findChild<QPushButton*>(QStringLiteral("choice5"));
    QVERIFY(letterChoice != nullptr && letterChoice->isChecked());
    auto* firstPhrase =
        palette->findChild<QPushButton*>(QStringLiteral("phraseButton0"));
    auto* secondPhrase =
        palette->findChild<QPushButton*>(QStringLiteral("phraseButton1"));
    QVERIFY(firstPhrase != nullptr && secondPhrase != nullptr);
    QCOMPARE(firstPhrase->text(), QStringLiteral("新年"));
    QCOMPARE(secondPhrase->text(), QStringLiteral("夏夜"));
    QVERIFY(firstPhrase->isChecked());
    QVERIFY(!secondPhrase->isChecked());
    palette->findChild<QPushButton*>(QStringLiteral("paletteCancelButton"))->click();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QTest::qWait(40);
    QCOMPARE(restored.session()->tubeText(redTube), std::string("新年"));
    QCOMPARE(restored.session()->tubeText(blueTube), std::string("夏夜"));

    clickButton(restored, "deliverButton");
    QTest::qWait(350);
    QCOMPARE(restored.currentPageName(), QStringLiteral("settlementPage"));
    QCOMPARE(restored.progress().balance, 30);
    const ShowArrangement& arrangement =
        restored.settlementPage()->arrangement();
    QCOMPARE(arrangement.shots.size(), std::size_t(2));
    QCOMPARE(arrangement.shots[0].color, Color::Red);
    QCOMPARE(arrangement.shots[0].shape, FireworkShape::Letter);
    QCOMPARE(arrangement.shots[0].text, QStringLiteral("新年"));
    QCOMPARE(arrangement.shots[1].color, Color::Blue);
    QCOMPARE(arrangement.shots[1].shape, FireworkShape::Letter);
    QCOMPARE(arrangement.shots[1].text, QStringLiteral("夏夜"));
    saveScreenshot(&restored, QStringLiteral("35-per-tube-phrase-shot"));

    clickButton(restored, "settlementReplayButton");
    QTest::qWait(100);
    QCOMPARE(restored.progress().balance, 30);
    QVERIFY(restored.settlementPage()->fireworks()->isPlaying());
    QCOMPARE(restored.settlementPage()->arrangement().shots.size(),
             std::size_t(2));
    QCOMPARE(restored.settlementPage()->arrangement().shots[0].color, Color::Red);
    QCOMPARE(restored.settlementPage()->arrangement().shots[0].text,
             QStringLiteral("新年"));
    QCOMPARE(restored.settlementPage()->arrangement().shots[1].color, Color::Blue);
    QCOMPARE(restored.settlementPage()->arrangement().shots[1].text,
             QStringLiteral("夏夜"));
}

QTEST_MAIN(UiWalkthroughTest)

#include "test_ui.moc"
