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

/// The order desk, reused as the history entry: every fixed order can be
/// replayed, and an unfinished run can be resumed or replaced after an
/// explicit confirmation.
class OrderDeskPage : public QWidget {
    Q_OBJECT

public:
    explicit OrderDeskPage(QWidget* parent = nullptr);

    void setProgress(const ProgressState& progress);
    void setCurrentRun(bool hasRun, int level, OrderType type, bool solved);
    void setMessage(const QString& text, bool error = false);
    void showSwitchPrompt(const QString& targetLabel);
    void hideSwitchPrompt();
    void showSaveError(const QString& error);
    void clearSaveError();

signals:
    void acceptRequested(int level, OrderType type);
    void shopRequested();
    void resumeRequested();
    void backRequested();
    void switchConfirmed();
    void switchCancelled();
    void retrySaveRequested();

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
    bool hasRun_ = false;
    int runLevel_ = 0;
    OrderType runType_ = OrderType::Normal;
    bool runSolved_ = false;

    QLabel* balanceLabel_ = nullptr;
    QLabel* messageLabel_ = nullptr;
    QLabel* runLabel_ = nullptr;
    QPushButton* resumeButton_ = nullptr;
    QFrame* switchPrompt_ = nullptr;
    QLabel* switchLabel_ = nullptr;
    QPushButton* switchConfirmButton_ = nullptr;
    QPushButton* switchCancelButton_ = nullptr;
    QLabel* saveErrorLabel_ = nullptr;
    QPushButton* retryButton_ = nullptr;
    std::vector<Card> cards_;
};

}  // namespace ui
