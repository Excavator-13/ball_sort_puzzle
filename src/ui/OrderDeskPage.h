#pragma once

#include "core/Progress.h"

#include <QWidget>

#include <vector>
#include "ui/CoreAliases.h"

class QLabel;
class QPushButton;
class QFrame;
class QLineEdit;
class QGridLayout;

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
    /// Select the page containing `level`; used when opening history so the
    /// current or newest order is visible without loading every page.
    void setFocusLevel(int level);
    void setBackToSettlement(bool backToSettlement);
    void setMessage(const QString& text, bool error = false);
    void showSwitchPrompt(const QString& targetLabel);
    void hideSwitchPrompt();
    void showSaveError(const QString& error);
    void clearSaveError();

    int currentPage() const { return page_; }
    int pageCount() const;

signals:
    void acceptRequested(int level);
    void shopRequested();
    void backRequested();
    void switchConfirmed();
    void switchCancelled();
    void retrySaveRequested();

private:
    struct Card {
        QFrame* frame = nullptr;
        QLabel* levelLabel = nullptr;
        QLabel* status = nullptr;
        QLabel* title = nullptr;
        MiniBoardWidget* preview = nullptr;
        QLabel* reward = nullptr;
        QLabel* orderHint = nullptr;
        QPushButton* accept = nullptr;
        int level = 0;
    };

    void buildUi();
    void refresh();
    void jumpToLevel();

    ProgressState progress_ = newProgress();
    int runLevel_ = 0;
    bool runSolved_ = false;
    int page_ = 0;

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
    QPushButton* prevButton_ = nullptr;
    QPushButton* nextButton_ = nullptr;
    QLabel* pageLabel_ = nullptr;
    QLineEdit* jumpEdit_ = nullptr;
    QPushButton* jumpButton_ = nullptr;
    QWidget* cardsContainer_ = nullptr;
    QGridLayout* cardsLayout_ = nullptr;
    std::vector<Card> cards_;
};

}  // namespace ui
