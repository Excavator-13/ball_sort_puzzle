#include "ui/MainWindow.h"

#include "core/Levels.h"
#include "ui/OrderDeskPage.h"
#include "ui/SettlementPage.h"
#include "ui/ShopPage.h"
#include "ui/SortingBoardWidget.h"
#include "ui/SortingPage.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QStackedWidget>

namespace ui {

MainWindow::MainWindow(std::unique_ptr<SaveStore> saveStore, QWidget* parent)
    : QMainWindow(parent),
      saveStore_(saveStore ? std::move(saveStore) : std::make_unique<SaveStore>()) {
    setWindowTitle(QStringLiteral("分拣小店 · 烟花铺"));
    setMinimumSize(1080, 740);
    resize(1180, 820);

    if (QApplication* app = qobject_cast<QApplication*>(QCoreApplication::instance())) {
        app->setStyleSheet(applicationStyleSheet());
        app->setFont(bodyFont(14));
    }

    buildUi();

    const SaveLoadResult loaded = saveStore_->load();
    progress_ = loaded.state;
    showOrderDesk();
    if (!loaded.ok) {
        desk_->setMessage(
            QStringLiteral("存档读取失败，已使用新档。%1").arg(loaded.error), true);
    }
}

void MainWindow::buildUi() {
    stack_ = new QStackedWidget();
    stack_->setObjectName(QStringLiteral("mainStack"));
    setCentralWidget(stack_);

    desk_ = new OrderDeskPage();
    sorting_ = new SortingPage();
    shop_ = new ShopPage();
    settlement_ = new SettlementPage();

    stack_->addWidget(desk_);
    stack_->addWidget(sorting_);
    stack_->addWidget(shop_);
    stack_->addWidget(settlement_);

    connect(desk_, &OrderDeskPage::acceptRequested, this, &MainWindow::handleAccept);
    connect(desk_, &OrderDeskPage::shopRequested, this, &MainWindow::showShop);
    connect(sorting_, &SortingPage::deliverRequested, this, &MainWindow::handleDeliver);
    connect(sorting_, &SortingPage::abandonRequested, this, &MainWindow::handleAbandon);
    connect(sorting_, &SortingPage::retrySaveRequested, this,
            &MainWindow::handleRetrySave);
    connect(shop_, &ShopPage::backRequested, this, [this]() {
        if (pendingPurchase_) {
            shop_->setMessage(
                QStringLiteral("还有一笔购买尚未保存，请先点击“重试保存”。"), true);
            return;
        }
        showOrderDesk();
    });
    connect(shop_, &ShopPage::buyRequested, this, &MainWindow::handlePurchase);
    connect(shop_, &ShopPage::retrySaveRequested, this, &MainWindow::handleRetrySave);
    connect(settlement_, &SettlementPage::deskRequested, this,
            &MainWindow::showOrderDesk);
    connect(settlement_, &SettlementPage::shopRequested, this, &MainWindow::showShop);
}

QString MainWindow::currentPageName() const {
    if (stack_ == nullptr || stack_->currentWidget() == nullptr) {
        return QString();
    }
    return stack_->currentWidget()->objectName();
}

void MainWindow::showOrderDesk() {
    desk_->setProgress(progress_);
    desk_->setMessage(QString());
    stack_->setCurrentWidget(desk_);
}

void MainWindow::showShop() {
    shop_->setProgress(progress_);
    if (!pendingPurchase_) {
        shop_->clearSaveError();
    }
    stack_->setCurrentWidget(shop_);
}

void MainWindow::handleAccept(int level, OrderType type) {
    startOrder(level, type);
}

void MainWindow::startOrder(int level, OrderType type) {
    if (level > progress_.maxUnlockedLevel) {
        desk_->setMessage(
            QStringLiteral("第 %1 关尚未开放，请先完成上一关的交货。").arg(level), true);
        return;
    }
    const std::optional<Puzzle> puzzle = makePuzzle(level, type);
    if (!puzzle) {
        desk_->setMessage(QStringLiteral("这个订单暂时无法接取。"), true);
        return;
    }
    pendingDelivery_.reset();
    pendingPurchase_.reset();
    pendingPurchaseItem_.clear();
    desk_->setMessage(QString());
    sorting_->begin(*puzzle, ownsLamp(progress_), progress_.balance);
    stack_->setCurrentWidget(sorting_);
}

void MainWindow::handleDeliver() {
    if (sorting_->session() == nullptr || pendingDelivery_) {
        return;
    }
    const std::optional<DeliveryResult> result = sorting_->session()->deliver();
    if (!result) {
        return;
    }

    // The session is already marked delivered, so a repeated click cannot pay
    // twice even if the save below fails.
    pendingDeliveryResult_ = *result;
    pendingDelivery_ = applyDelivery(progress_, sorting_->session()->puzzle().level,
                                     result->total, levelCount());
    attemptDeliverySave();
}

void MainWindow::attemptDeliverySave() {
    if (!pendingDelivery_) {
        return;
    }
    QString error;
    if (!saveStore_->save(*pendingDelivery_, &error)) {
        sorting_->showSaveError(error);
        return;
    }

    progress_ = *pendingDelivery_;
    const DeliveryResult result = pendingDeliveryResult_;
    const std::vector<Color> order = sorting_->session()->completionOrder();
    const bool starShape = ownsStar(progress_);
    const bool preferenceOrder = sorting_->session()->puzzle().hasPreference();
    const int level = sorting_->session()->puzzle().level;
    pendingDelivery_.reset();

    stack_->setCurrentWidget(settlement_);
    settlement_->showResult(
        result, progress_.balance, order, starShape, preferenceOrder,
        QStringLiteral("第 %1 关 · %2").arg(level).arg(levelTitle(level)));
}

void MainWindow::handleRetrySave() {
    if (pendingDelivery_) {
        attemptDeliverySave();
        return;
    }
    if (pendingPurchase_) {
        attemptPurchaseSave();
    }
}

void MainWindow::handleAbandon() {
    if (pendingDelivery_) {
        return;
    }
    if (sorting_->session() != nullptr) {
        sorting_->board()->clearAnimations();
    }
    showOrderDesk();
    desk_->setMessage(
        QStringLiteral("已放弃本单，移球进度已清除；余额和关卡进度保持不变。"), false);
}

void MainWindow::handlePurchase(const QString& itemId) {
    if (pendingPurchase_) {
        if (pendingPurchaseItem_ == itemId) {
            attemptPurchaseSave();
        } else {
            shop_->setMessage(
                QStringLiteral("上一笔购买尚未保存，请先点击“重试保存”。"), true);
        }
        return;
    }

    const PurchaseEvaluation evaluation =
        evaluatePurchase(progress_, itemId.toStdString());
    if (!evaluation.ok()) {
        const ShopItem* item = findShopItem(itemId.toStdString());
        if (evaluation.error == PurchaseError::AlreadyOwned) {
            shop_->setMessage(QStringLiteral("这件商品已经拥有，不会重复扣款。"), false);
        } else if (evaluation.error == PurchaseError::InsufficientFunds && item) {
            shop_->setMessage(
                QStringLiteral("余额不足，还差 %1。再完成一单就可以买下它。")
                    .arg(money(item->price - progress_.balance)),
                true);
        } else {
            shop_->setMessage(QStringLiteral("无法购买这件商品。"), true);
        }
        shop_->setProgress(progress_);
        return;
    }

    pendingPurchase_ = evaluation.candidate;
    pendingPurchaseItem_ = itemId;
    attemptPurchaseSave();
}

void MainWindow::attemptPurchaseSave() {
    if (!pendingPurchase_) {
        return;
    }
    QString error;
    if (!saveStore_->save(*pendingPurchase_, &error)) {
        shop_->showSaveError(error);
        return;
    }

    const QString itemId = pendingPurchaseItem_;
    const ShopItem* item = findShopItem(itemId.toStdString());
    progress_ = *pendingPurchase_;
    pendingPurchase_.reset();
    pendingPurchaseItem_.clear();

    shop_->setProgress(progress_);
    shop_->clearSaveError();
    shop_->setMessage(
        QStringLiteral("已购买%1，扣款 %2。下次进入对应场景就会生效。")
            .arg(itemId == QLatin1String(kLampItemId) ? QStringLiteral("工作台灯牌")
                                                      : QStringLiteral("星形烟花"),
                 money(item != nullptr ? item->price : 0)),
        false);
    if (itemId == QLatin1String(kStarItemId)) {
        shop_->playStarPreview();
    }
}

}  // namespace ui
