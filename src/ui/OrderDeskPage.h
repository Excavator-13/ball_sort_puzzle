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
    void setCurrentRun(int level, bool solved);
    void setBackToSettlement(bool backToSettlement);
    void setMessage(const QString& text, bool error = false);
    void showSwitchPrompt(const QString& targetLabel);
    void hideSwitchPrompt();
    void showSaveError(const QString& error);
    void clearSaveError();

signals:
    void acceptRequested(int level);
    void shopRequested();
    void backRequested();
    void switchConfirmed();
    void switchCancelled();
    void retrySaveRequested();

private:
    struct Card {
        QLabel* status = nullptr;
        QPushButton* accept = nullptr;
    };

    void buildUi();
    void refresh();

    ProgressState progress_ = newProgress();
    int runLevel_ = 0;
    bool runSolved_ = false;

    QLabel* balanceLabel_ = nullptr;
    QLabel* messageLabel_ = nullptr;
    QLabel* runLabel_ = nullptr;
    QPushButton* backButton_ = nullptr;
    QFrame* switchPrompt_ = nullptr;
    QLabel* switchLabel_ = nullptr;
    QPushButton* switchConfirmButton_ = nullptr;
    QPushButton* switchCancelButton_ = nullptr;
    QLabel* saveErrorLabel_ = nullptr;
    QPushButton* retryButton_ = nullptr;
    std::vector<Card> cards_;
};

}  // namespace ui
