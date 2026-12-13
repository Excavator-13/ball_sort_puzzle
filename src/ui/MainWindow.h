#pragma once

#include "core/Board.h"
#include "core/Progress.h"
#include "persistence/SaveStore.h"
#include "ui/FireworksPainter.h"

#include <QMainWindow>

#include <memory>
#include <optional>
#include <vector>
#include "ui/CoreAliases.h"

class QStackedWidget;
class QCloseEvent;

namespace ui {

class OrderDeskPage;
class SortingPage;
class ShopPage;
class SettlementPage;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(std::unique_ptr<SaveStore> saveStore = nullptr,
                        ChallengeClock::NowFn clock = {},
                        QWidget* parent = nullptr);

    const ProgressState& progress() const { return progress_; }
    SaveStore* saveStore() const { return saveStore_.get(); }
    SortingSession* session() const { return session_.get(); }
    bool hasUnfinishedRun() const;

    OrderDeskPage* deskPage() const { return desk_; }
    SortingPage* sortingPage() const { return sorting_; }
    ShopPage* shopPage() const { return shop_; }
    SettlementPage* settlementPage() const { return settlement_; }

    QString currentPageName() const;
    void startOrder(int level, OrderType type);
    void openWorkbench();
    void showHistory();
    void showShop();

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    struct PendingAccept {
        int level = 1;
        OrderType type = OrderType::Normal;
    };

    void buildUi();
    void loadAndStart();
    bool restoreRun(const RunSnapshot& run);
    void startOrderInternal(int level, OrderType type, bool show, bool save);
    void handleAccept(int level, OrderType type);
    void handleDeliver();
    void attemptDeliverySave();
    void finishDelivery();
    void handleRetrySave();
    void handleAbandon();
    void handlePurchase(const QString& itemId, const QString& customText);
    void attemptPurchaseSave();
    void handleEquip(const QString& itemId, bool equipped);
    void attemptEquipSave();
    void autoSaveRun();
    void applyLoadout();
    std::optional<RunSnapshot> currentRunSnapshot() const;
    ShowArrangement buildArrangement() const;
    QString nextOrderLabel(int level) const;
    void handleNextOrder();
    void confirmSwitch();
    void cancelSwitch();
    void showPage(QWidget* page);
    QString purchaseMessage(const QString& itemId) const;

    std::unique_ptr<SaveStore> saveStore_;
    ChallengeClock::NowFn clock_;
    ProgressState progress_ = newProgress();
    std::unique_ptr<SortingSession> session_;

    QStackedWidget* stack_ = nullptr;
    OrderDeskPage* desk_ = nullptr;
    SortingPage* sorting_ = nullptr;
    ShopPage* shop_ = nullptr;
    SettlementPage* settlement_ = nullptr;

    QString shopReturnPage_;
    std::optional<PendingAccept> pendingAccept_;
    std::optional<ProgressState> pendingDelivery_;
    DeliveryResult pendingDeliveryResult_;
    std::optional<ProgressState> pendingPurchase_;
    QString pendingPurchaseItem_;
    std::optional<ProgressState> pendingEquip_;
    QString pendingEquipItem_;
    bool pendingEquipValue_ = false;
    std::optional<SaveData> pendingRunSave_;
};

}  // namespace ui
