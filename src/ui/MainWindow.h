#pragma once

#include "core/Board.h"
#include "core/Progress.h"
#include "persistence/SaveStore.h"

#include <QMainWindow>

#include <memory>
#include <optional>
#include "ui/CoreAliases.h"

class QStackedWidget;

namespace ui {

class OrderDeskPage;
class SortingPage;
class ShopPage;
class SettlementPage;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(std::unique_ptr<SaveStore> saveStore = nullptr,
                        QWidget* parent = nullptr);

    const ProgressState& progress() const { return progress_; }
    SaveStore* saveStore() const { return saveStore_.get(); }

    OrderDeskPage* deskPage() const { return desk_; }
    SortingPage* sortingPage() const { return sorting_; }
    ShopPage* shopPage() const { return shop_; }
    SettlementPage* settlementPage() const { return settlement_; }

    QString currentPageName() const;
    void startOrder(int level, OrderType type);
    void showOrderDesk();
    void showShop();

private:
    void buildUi();
    void handleAccept(int level, OrderType type);
    void handleDeliver();
    void handleRetrySave();
    void handleAbandon();
    void handlePurchase(const QString& itemId);
    void attemptDeliverySave();
    void attemptPurchaseSave();

    std::unique_ptr<SaveStore> saveStore_;
    ProgressState progress_ = newProgress();

    QStackedWidget* stack_ = nullptr;
    OrderDeskPage* desk_ = nullptr;
    SortingPage* sorting_ = nullptr;
    ShopPage* shop_ = nullptr;
    SettlementPage* settlement_ = nullptr;

    std::optional<ProgressState> pendingDelivery_;
    DeliveryResult pendingDeliveryResult_;
    std::optional<ProgressState> pendingPurchase_;
    QString pendingPurchaseItem_;
};

}  // namespace ui
