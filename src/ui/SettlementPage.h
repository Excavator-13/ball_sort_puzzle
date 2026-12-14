#pragma once

#include "core/Board.h"
#include "ui/FireworksPainter.h"

#include <QWidget>

#include "ui/CoreAliases.h"

class QLabel;
class QGridLayout;
class QPushButton;

namespace ui {

class FireworksWidget;

class SettlementPage : public QWidget {
    Q_OBJECT

public:
    explicit SettlementPage(QWidget* parent = nullptr);

    void showResult(const DeliveryResult& result, qint64 newBalance,
                    const ShowArrangement& arrangement,
                    const QString& orderLabel,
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
    void rebuildOrderChips();
    void onBurstStarted(int index, Color color);

    QLabel* orderLabel_ = nullptr;
    QLabel* baseLabel_ = nullptr;
    QLabel* timingLabel_ = nullptr;
    QLabel* orderTipLabel_ = nullptr;
    QLabel* balanceLabel_ = nullptr;
    QLabel* burstLabel_ = nullptr;
    QWidget* chipContainer_ = nullptr;
    QGridLayout* chipLayout_ = nullptr;
    QPushButton* nextButton_ = nullptr;
    QPushButton* replayButton_ = nullptr;
    FireworksWidget* fireworks_ = nullptr;
    ShowArrangement arrangement_;
};

}  // namespace ui
