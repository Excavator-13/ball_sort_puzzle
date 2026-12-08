#pragma once

#include "core/Board.h"

#include <QWidget>

#include <vector>
#include "ui/CoreAliases.h"

class QLabel;
class QHBoxLayout;

namespace ui {

class FireworksWidget;

class SettlementPage : public QWidget {
    Q_OBJECT

public:
    explicit SettlementPage(QWidget* parent = nullptr);

    void showResult(const DeliveryResult& result, int newBalance,
                    const std::vector<Color>& order, bool starShape,
                    bool preferenceOrder, const QString& orderLabel);
    FireworksWidget* fireworks() const { return fireworks_; }

signals:
    void deskRequested();
    void shopRequested();

protected:
    void hideEvent(QHideEvent* event) override;

private:
    void buildUi();
    void rebuildOrderChips(const std::vector<Color>& order);
    void onBurstStarted(int index, Color color);

    QLabel* subtitle_ = nullptr;
    QLabel* orderLabel_ = nullptr;
    QLabel* baseLabel_ = nullptr;
    QLabel* tipLabel_ = nullptr;
    QWidget* tipRowWidget_ = nullptr;
    QLabel* balanceLabel_ = nullptr;
    QLabel* burstLabel_ = nullptr;
    QLabel* lookLabel_ = nullptr;
    QWidget* chipContainer_ = nullptr;
    QHBoxLayout* chipLayout_ = nullptr;
    QLabel* completionSummary_ = nullptr;
    FireworksWidget* fireworks_ = nullptr;
    std::vector<Color> order_;
};

}  // namespace ui
