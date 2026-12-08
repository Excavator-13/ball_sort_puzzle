#pragma once

#include "core/Progress.h"

#include <QWidget>

#include <vector>
#include "ui/CoreAliases.h"

class QLabel;
class QPushButton;
class QFrame;

namespace ui {

class MiniBoardWidget;

class OrderDeskPage : public QWidget {
    Q_OBJECT

public:
    explicit OrderDeskPage(QWidget* parent = nullptr);

    void setProgress(const ProgressState& progress);
    void setMessage(const QString& text, bool error = false);

signals:
    void acceptRequested(int level, OrderType type);
    void shopRequested();

private:
    struct Card {
        QFrame* frame = nullptr;
        QLabel* status = nullptr;
        QPushButton* normal = nullptr;
        QPushButton* preference = nullptr;
    };

    void buildUi();
    void refresh();

    ProgressState progress_ = newProgress();
    QLabel* balanceLabel_ = nullptr;
    QLabel* messageLabel_ = nullptr;
    std::vector<Card> cards_;
};

}  // namespace ui
