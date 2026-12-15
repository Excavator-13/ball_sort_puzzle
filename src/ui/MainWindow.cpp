#include "ui/MainWindow.h"

#include "core/Levels.h"
#include "ui/FireworksPainter.h"
#include "ui/OrderDeskPage.h"
#include "ui/SettlementPage.h"
#include "ui/ShopPage.h"
#include "ui/SortingBoardWidget.h"
#include "ui/SortingPage.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QCloseEvent>
#include <QRandomGenerator>
#include <QStackedWidget>

#include <algorithm>

namespace ui {

MainWindow::MainWindow(std::unique_ptr<SaveStore> saveStore,
                       ChallengeClock::NowFn clock, QWidget* parent)
    : QMainWindow(parent),
      saveStore_(saveStore ? std::move(saveStore) : std::make_unique<SaveStore>()),
      clock_(std::move(clock)) {
    setWindowTitle(QStringLiteral("分拣小店 · 烟花铺"));
    setMinimumSize(1080, 740);
    resize(1180, 820);

    if (QApplication* app = qobject_cast<QApplication*>(QCoreApplication::instance())) {
        app->setStyleSheet(applicationStyleSheet());
        app->setFont(bodyFont(14));
    }

    buildUi();
    loadAndStart();
}

bool MainWindow::hasUnfinishedRun() const {
    return session_ != nullptr && !session_->delivered();
}

void MainWindow::buildUi() {
    stack_ = new QStackedWidget();
    stack_->setObjectName(QStringLiteral("mainStack"));
    setCentralWidget(stack_);

    sorting_ = new SortingPage();
    desk_ = new OrderDeskPage();
    shop_ = new ShopPage();
    settlement_ = new SettlementPage();

    stack_->addWidget(sorting_);
    stack_->addWidget(desk_);
    stack_->addWidget(shop_);
    stack_->addWidget(settlement_);

    connect(sorting_, &SortingPage::deliverRequested, this, &MainWindow::handleDeliver);
    connect(sorting_, &SortingPage::abandonRequested, this, &MainWindow::handleAbandon);
    connect(sorting_, &SortingPage::retrySaveRequested, this,
            &MainWindow::handleRetrySave);
    connect(sorting_, &SortingPage::runChanged, this, &MainWindow::autoSaveRun);
    connect(sorting_, &SortingPage::historyRequested, this, &MainWindow::showHistory);
    connect(sorting_, &SortingPage::shopRequested, this, &MainWindow::showShop);

    connect(desk_, &OrderDeskPage::acceptRequested, this, &MainWindow::handleAccept);
    connect(desk_, &OrderDeskPage::shopRequested, this, &MainWindow::showShop);
    connect(desk_, &OrderDeskPage::backRequested, this, [this]() {
        if (historyFromSettlement_) {
            showPage(settlement_);
        } else {
            openWorkbench();
        }
    });
    connect(desk_, &OrderDeskPage::switchConfirmed, this, &MainWindow::confirmSwitch);
    connect(desk_, &OrderDeskPage::switchCancelled, this, &MainWindow::cancelSwitch);
    connect(desk_, &OrderDeskPage::retrySaveRequested, this,
            &MainWindow::handleRetrySave);

    connect(shop_, &ShopPage::backRequested, this, [this]() {
        if (pendingPurchase_ || pendingEquip_) {
            shop_->setMessage(
                QStringLiteral("还有一笔外观变更尚未保存，请先点击“重试保存”。"), true);
            return;
        }
        if (shopReturnPage_ == QStringLiteral("settlementPage")) {
            showPage(settlement_);
        } else if (shopReturnPage_ == QStringLiteral("deskPage")) {
            desk_->setProgress(progress_);
            showPage(desk_);
        } else {
            openWorkbench();
        }
    });
    connect(shop_, &ShopPage::buyRequested, this, &MainWindow::handlePurchase);
    connect(shop_, &ShopPage::equipRequested, this, &MainWindow::handleEquip);
    connect(shop_, &ShopPage::retrySaveRequested, this,
            &MainWindow::handleRetrySave);

    connect(settlement_, &SettlementPage::deskRequested, this,
            &MainWindow::showHistory);
    connect(settlement_, &SettlementPage::shopRequested, this, &MainWindow::showShop);
    connect(settlement_, &SettlementPage::nextRequested, this,
            &MainWindow::handleNextOrder);
}

void MainWindow::loadAndStart() {
    const SaveLoadResult loaded = saveStore_->load();
    progress_ = loaded.state;

    bool restored = false;
    if (loaded.ok && loaded.run) {
        restored = restoreRun(*loaded.run);
    }
    if (!restored) {
        const int level = std::clamp(progress_.maxUnlockedLevel, 1,
                                     kMaxLevel);
        startOrderInternal(level, false, false);
    }

    openWorkbench();

    if (!loaded.ok) {
        sorting_->setMessage(
            QStringLiteral("存档读取失败，已使用新档：%1").arg(loaded.error), true);
    } else if (loaded.runDiscarded) {
        sorting_->setMessage(
            QStringLiteral("局内进度无法恢复，已回到本关的准备阶段；余额和外观仍在。"),
            false);
    } else if (loaded.migratedFromV1) {
        sorting_->setMessage(
            QStringLiteral("旧版存档已升级到 v5：余额、已购外观与开放关卡已保留，"
                           "已购灯牌和星形默认启用。"),
            false);
    } else if (loaded.migratedFromV2) {
        sorting_->setMessage(
            QStringLiteral("旧版存档已升级到 v5：余额、外观和未完成订单已保留；"
                           "v2 中已通关第三关的进度会开放第四关。"),
            false);
    } else if (loaded.migratedFromV4) {
        sorting_->setMessage(
            QStringLiteral("旧版存档已升级到 v5：原有短句、装备与未交货配置已保留。"),
            false);
    }
}

bool MainWindow::restoreRun(const RunSnapshot& run) {
    if (run.level < 1 || run.level > progress_.maxUnlockedLevel) {
        return false;
    }
    const std::optional<Puzzle> puzzle = makePuzzle(run.level, run.type);
    if (!puzzle) {
        return false;
    }
    auto session = std::make_unique<SortingSession>(*puzzle, run.challenges, clock_);
    if (!session->restoreRun(run)) {
        return false;
    }
    session_ = std::move(session);
    return true;
}

void MainWindow::startOrder(int level) {
    startOrderInternal(level, true, true);
}

void MainWindow::startOrderInternal(int level, bool show, bool save) {
    if (level < 1 || level > kMaxLevel) {
        desk_->setMessage(QStringLiteral("没有第 %1 关，关卡编号超出范围。").arg(level), true);
        return;
    }
    if (level > progress_.maxUnlockedLevel) {
        desk_->setMessage(
            QStringLiteral("第 %1 关尚未开放，请先完成上一关的交货。").arg(level), true);
        return;
    }
    const std::optional<Puzzle> puzzle = makePuzzle(level, OrderType::Normal);
    if (!puzzle) {
        desk_->setMessage(QStringLiteral("这个订单暂时无法接取。"), true);
        return;
    }

    pendingAccept_.reset();
    pendingDelivery_.reset();
    pendingPurchase_.reset();
    pendingEquip_.reset();
    pendingPurchaseItem_.clear();
    pendingPurchaseText_.clear();
    desk_->hideSwitchPrompt();
    desk_->setMessage(QString());

    session_ = std::make_unique<SortingSession>(*puzzle, ChallengeOptions{}, clock_);
    sorting_->setSession(session_.get());
    applyLoadout();
    sorting_->refresh();
    if (show) {
        showPage(sorting_);
    }
    if (save) {
        autoSaveRun();
    }
}

void MainWindow::openWorkbench() {
    if (!session_ || session_->delivered()) {
        // A delivered session has no resumable board anymore; entering the
        // workbench again starts the highest open order from its initial board.
        const int level = std::clamp(progress_.maxUnlockedLevel, 1,
                                     kMaxLevel);
        startOrderInternal(level, false, false);
    }
    if (session_ == nullptr) {
        return;
    }
    if (sorting_->session() != session_.get()) {
        sorting_->setSession(session_.get());
    }
    applyLoadout();
    session_->resumeClock();
    sorting_->refresh();
    showPage(sorting_);
}

void MainWindow::showHistory() {
    if (pendingDelivery_) {
        return;
    }
    historyFromSettlement_ = stack_->currentWidget() == settlement_;
    desk_->setBackToSettlement(historyFromSettlement_);
    if (hasUnfinishedRun()) {
        session_->pauseClock();
        autoSaveRun();
    }
    desk_->setProgress(progress_);
    const bool hasRun = hasUnfinishedRun();
    desk_->setCurrentRun(hasRun ? session_->puzzle().level : 0,
                         hasRun && session_->isSolved());
    desk_->setFocusLevel(
        hasRun ? session_->puzzle().level : progress_.maxUnlockedLevel);
    desk_->hideSwitchPrompt();
    desk_->setMessage(QString());
    pendingAccept_.reset();
    showPage(desk_);
}

void MainWindow::showShop() {
    if (pendingDelivery_) {
        return;
    }
    shopReturnPage_ = currentPageName();
    if (shopReturnPage_ == QStringLiteral("sortingPage") && hasUnfinishedRun()) {
        session_->pauseClock();
        autoSaveRun();
    }
    shop_->setProgress(progress_);
    if (!pendingPurchase_ && !pendingEquip_) {
        shop_->clearSaveError();
    }
    showPage(shop_);
}

void MainWindow::showPage(QWidget* page) {
    if (page == nullptr) {
        return;
    }
    stack_->setCurrentWidget(page);
}

QString MainWindow::currentPageName() const {
    if (stack_ == nullptr || stack_->currentWidget() == nullptr) {
        return QString();
    }
    return stack_->currentWidget()->objectName();
}

void MainWindow::handleAccept(int level) {
    if (hasUnfinishedRun()) {
        const Puzzle& current = session_->puzzle();
        if (current.level == level) {
            openWorkbench();
            return;
        }
        pendingAccept_ = level;
        desk_->showSwitchPrompt(
            QStringLiteral("第 %1 关 · %2").arg(level).arg(levelTitle(level)));
        desk_->setMessage(QString());
        return;
    }
    startOrder(level);
}

void MainWindow::confirmSwitch() {
    if (!pendingAccept_) {
        return;
    }
    const int level = *pendingAccept_;
    pendingAccept_.reset();
    desk_->hideSwitchPrompt();
    startOrder(level);
}

void MainWindow::cancelSwitch() {
    pendingAccept_.reset();
    desk_->hideSwitchPrompt();
    desk_->setMessage(QStringLiteral("已取消切换"), false);
}

void MainWindow::handleDeliver() {
    if (session_ == nullptr || session_->delivered() || pendingDelivery_) {
        return;
    }
    const std::optional<DeliveryResult> result = session_->deliveryResult();
    if (!result) {
        return;
    }

    pendingDelivery_ = applyDelivery(progress_, session_->puzzle().level,
                                     result->total(), kMaxLevel);
    if (!pendingDelivery_) {
        sorting_->setMessage(QStringLiteral("余额无法容纳本次报酬，订单尚未交货。"), true);
        return;
    }
    // Mark the session delivered before saving so a retry cannot pay twice.
    session_->deliver();
    pendingDeliveryResult_ = *result;
    attemptDeliverySave();
}

void MainWindow::attemptDeliverySave() {
    if (!pendingDelivery_) {
        return;
    }
    QString error;
    if (!saveStore_->save(SaveData{*pendingDelivery_, std::nullopt}, &error)) {
        sorting_->showSaveError(error);
        return;
    }

    progress_ = *pendingDelivery_;
    pendingDelivery_.reset();
    pendingRunSave_.reset();
    sorting_->clearSaveError();
    finishDelivery();
}

void MainWindow::finishDelivery() {
    if (session_ == nullptr) {
        return;
    }
    const int level = session_->puzzle().level;
    const ShowArrangement arrangement = buildArrangement();

    showPage(settlement_);
    settlement_->showResult(
        pendingDeliveryResult_, progress_.balance, arrangement,
        QStringLiteral("第 %1 关 · %2").arg(level).arg(levelTitle(level)),
        nextOrderLabel(level));
}

ShowArrangement MainWindow::buildArrangement() const {
    std::vector<FireworkShape> shapes;
    std::vector<QString> texts;
    if (session_ != nullptr) {
        for (Color color : session_->completionOrder()) {
            const int tube = session_->completedTubeFor(color);
            FireworkShape shape =
                tube >= 0 ? session_->tubeShape(tube) : FireworkShape::Default;
            QString text;
            if (shape == FireworkShape::Default) {
                shape = isEquipped(progress_, kSakuraItemId) ? FireworkShape::Sakura :
                        isEquipped(progress_, kStarItemId) ? FireworkShape::Star
                                                           : FireworkShape::Circle;
            }
            if (isTextShape(shape)) {
                const std::string style =
                    shape == FireworkShape::Letter ? kLetterItemId : kTextItemId;
                const std::string phrase = tube >= 0 ? session_->tubeText(tube)
                                                     : std::string();
                if (!ownsTextPhrase(progress_, style, phrase)) {
                    shape = FireworkShape::Circle;
                } else {
                    text = QString::fromStdString(phrase);
                }
            }
            if (shape != FireworkShape::Circle && !ownsItem(progress_, shapeCode(shape))) {
                shape = FireworkShape::Circle;
                text.clear();
            }
            shapes.push_back(shape);
            texts.push_back(isTextShape(shape) ? text : QString());
        }
    }

    const bool lakeside = isEquipped(progress_, kLakeItemId);
    const unsigned int seed = QRandomGenerator::global()->generate();
    return planShowWithTexts(session_ != nullptr ? session_->completionOrder()
                                                 : std::vector<Color>(),
                             shapes, texts, lakeside, seed,
                             isEquipped(progress_, kFestivalItemId));
}

QString MainWindow::nextOrderLabel(int level) const {
    if (level < kMaxLevel) {
        return QStringLiteral("接下一单 · 第 %1 关").arg(level + 1);
    }
    return QStringLiteral("重玩本关");
}

void MainWindow::handleNextOrder() {
    if (session_ == nullptr) {
        return;
    }
    const int level = session_->puzzle().level;
    startOrder(level < kMaxLevel ? level + 1 : level);
}

void MainWindow::handleRetrySave() {
    if (pendingDelivery_) {
        attemptDeliverySave();
        return;
    }
    if (pendingPurchase_) {
        attemptPurchaseSave();
        return;
    }
    if (pendingEquip_) {
        attemptEquipSave();
        return;
    }
    if (!pendingRunSave_) {
        return;
    }
    QString error;
    if (!saveStore_->save(*pendingRunSave_, &error)) {
        sorting_->showAutoSaveError(error);
        desk_->showSaveError(error);
        return;
    }
    pendingRunSave_.reset();
    sorting_->clearSaveError();
    desk_->clearSaveError();
}

void MainWindow::handleAbandon() {
    if (session_ == nullptr || session_->delivered() || pendingDelivery_) {
        return;
    }
    session_.reset();
    sorting_->setSession(nullptr);
    autoSaveRun();
    showHistory();
}

std::optional<RunSnapshot> MainWindow::currentRunSnapshot() const {
    if (!hasUnfinishedRun()) {
        return std::nullopt;
    }
    return session_->snapshot();
}

void MainWindow::autoSaveRun() {
    if (pendingDelivery_) {
        return;
    }
    const SaveData data{progress_, currentRunSnapshot()};
    QString error;
    if (saveStore_->save(data, &error)) {
        pendingRunSave_.reset();
        if (!pendingPurchase_ && !pendingEquip_) {
            sorting_->clearSaveError();
            desk_->clearSaveError();
        }
        return;
    }
    pendingRunSave_ = data;
    sorting_->showAutoSaveError(error);
    desk_->showSaveError(error);
}

void MainWindow::applyLoadout() {
    sorting_->setBalance(progress_.balance);
    SortingPage::Loadout loadout;
    loadout.sakura = ownsItem(progress_, kSakuraItemId);
    loadout.sakuraEquipped = isEquipped(progress_, kSakuraItemId);
    loadout.letter = ownsItem(progress_, kLetterItemId);
    loadout.letterFirst = isEquipped(progress_, kLetterItemId);
    loadout.starOwned = ownsItem(progress_, kStarItemId);
    loadout.starEquipped = isEquipped(progress_, kStarItemId);
    loadout.textOwned = ownsItem(progress_, kTextItemId);
    loadout.textPhrases = progress_.textPhrases;
    sorting_->setLoadout(loadout);

    SortingBoardWidget* board = sorting_->board();
    board->setFestival(isEquipped(progress_, kLanternItemId), isEquipped(progress_, kWorkshopItemId),
                       isEquipped(progress_, kPaperItemId));
    board->setLampOwned(isEquipped(progress_, kLampItemId));
    board->setWoodOwned(isEquipped(progress_, kWoodItemId));
    board->setRedGoldWrapper(isEquipped(progress_, kWrapperItemId));
}

void MainWindow::handlePurchase(const QString& itemId, const QString& customText) {
    const QString phrase =
        QString::fromStdString(trimCustomText(customText.toStdString()));
    if (pendingPurchase_) {
        if (pendingPurchaseItem_ == itemId &&
            pendingPurchaseText_ == phrase) {
            attemptPurchaseSave();
        } else {
            shop_->setMessage(
                QStringLiteral("上一笔外观变更尚未保存，请先点击“重试保存”。"), true);
        }
        return;
    }
    if (pendingEquip_) {
        shop_->setMessage(
            QStringLiteral("上一笔换装尚未保存，请先点击“重试保存”。"), true);
        return;
    }

    const PurchaseEvaluation evaluation =
        evaluatePurchase(progress_, itemId.toStdString(), phrase.toStdString());
    if (!evaluation.ok()) {
        const ShopItem* item = findShopItem(itemId.toStdString());
        if (evaluation.error == PurchaseError::AlreadyCollected) {
            shop_->setMessage(QStringLiteral("这句短句已收藏，不会重复扣款。"), false);
        } else if (evaluation.error == PurchaseError::AlreadyOwned) {
            shop_->setMessage(QStringLiteral("这件商品已经拥有，不会重复扣款。"), false);
        } else if (evaluation.error == PurchaseError::InsufficientFunds && item) {
            shop_->setMessage(
                QStringLiteral("余额不足 · 差 %1")
                    .arg(money(item->price - progress_.balance)),
                true);
        } else if (evaluation.error == PurchaseError::InvalidText) {
            shop_->setMessage(
                QStringLiteral("文字烟花需要 1–6 个可显示的字，请修改后再购买。"), true);
        } else {
            shop_->setMessage(QStringLiteral("无法购买这件商品。"), true);
        }
        shop_->setProgress(progress_);
        return;
    }

    if (isTextItem(itemId.toStdString()) && !hasDisplayableTextOutline(phrase)) {
        shop_->setMessage(
            QStringLiteral("文字烟花需要 1–6 个可显示的字，请修改后再购买。"), true);
        return;
    }

    pendingPurchase_ = evaluation.candidate;
    pendingPurchaseItem_ = itemId;
    pendingPurchaseText_ = phrase;
    attemptPurchaseSave();
}

void MainWindow::attemptPurchaseSave() {
    if (!pendingPurchase_) {
        return;
    }
    QString error;
    if (!saveStore_->save(SaveData{*pendingPurchase_, currentRunSnapshot()}, &error)) {
        shop_->showSaveError(error);
        return;
    }

    const QString itemId = pendingPurchaseItem_;
    const QString phrase = pendingPurchaseText_;
    const bool textPurchase = isTextItem(itemId.toStdString());
    progress_ = *pendingPurchase_;
    pendingPurchase_.reset();
    pendingPurchaseItem_.clear();
    pendingPurchaseText_.clear();
    pendingRunSave_.reset();

    applyLoadout();
    shop_->setProgress(progress_);
    shop_->clearSaveError();

    if (itemId == QLatin1String(kStarItemId)) {
        shop_->playStarPreview();
    } else if (textPurchase) {
        shop_->playTextPreview(itemId.toStdString(), phrase);
    }
}

void MainWindow::handleEquip(const QString& itemId, bool equipped) {
    if (pendingPurchase_ || pendingEquip_) {
        shop_->setMessage(
            QStringLiteral("还有一笔外观变更尚未保存，请先点击“重试保存”。"), true);
        return;
    }
    ProgressState candidate = progress_;
    const bool changed =
        equipped ? equipItem(candidate, itemId.toStdString())
                 : unequipItem(candidate, itemId.toStdString());
    if (!changed) {
        shop_->setMessage(QStringLiteral("请先购买这件外观，再切换装备。"), true);
        return;
    }
    pendingEquip_ = candidate;
    attemptEquipSave();
}

void MainWindow::attemptEquipSave() {
    if (!pendingEquip_) {
        return;
    }
    QString error;
    if (!saveStore_->save(SaveData{*pendingEquip_, currentRunSnapshot()}, &error)) {
        shop_->showEquipSaveError(error);
        return;
    }

    progress_ = *pendingEquip_;
    pendingEquip_.reset();
    pendingRunSave_.reset();

    applyLoadout();
    shop_->setProgress(progress_);
    shop_->clearSaveError();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (!pendingDelivery_ && !pendingPurchase_ && !pendingEquip_) {
        autoSaveRun();
    }
    QMainWindow::closeEvent(event);
}

}  // namespace ui
