#pragma once

#include "core/Board.h"
#include "ui/FireworksPainter.h"

#include <QWidget>

#include <vector>
#include "ui/CoreAliases.h"

class QLabel;
class QHBoxLayout;
class QPushButton;

namespace ui {

class FireworksWidget;

class SettlementPage : public QWidget {
    Q_OBJECT

public:
    explicit SettlementPage(QWidget* parent = nullptr);

    void showResult(const DeliveryResult& result, int newBalance,
                    const ShowArrangement& arrangement,
                    const std::vector<Color>& order, const QString& orderLabel,
                    const QString& nextLabel);
    /// Replays the stored arrangement; never changes money.
    void replay();

    FireworksWidget* fireworks() const { return fireworks_; }
    const ShowArrangement& arrangement() const { return arrangement_; }

signals:
    void deskRequested();
    void shopRequested();
    void nextRequested();

protected:
    void hideEvent(QHideEvent* event) override;

private:
    void buildUi();
    void rebuildOrderChips(const std::vector<Color>& order,
                           const ShowArrangement& arrangement);
    void onBurstStarted(int index, Color color);

    QLabel* subtitle_ = nullptr;
    QLabel* orderLabel_ = nullptr;
    QLabel* baseLabel_ = nullptr;
    QLabel* timingLabel_ = nullptr;
    QLabel* orderTipLabel_ = nullptr;
    QLabel* balanceLabel_ = nullptr;
    QLabel* burstLabel_ = nullptr;
    QLabel* lookLabel_ = nullptr;
    QWidget* chipContainer_ = nullptr;
    QHBoxLayout* chipLayout_ = nullptr;
    QLabel* completionSummary_ = nullptr;
    QPushButton* nextButton_ = nullptr;
    QPushButton* replayButton_ = nullptr;
    FireworksWidget* fireworks_ = nullptr;
    ShowArrangement arrangement_;
    std::vector<Color> order_;
};

}  // namespace ui
