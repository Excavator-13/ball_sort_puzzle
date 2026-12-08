#pragma once

#include "core/Board.h"

#include <QWidget>

#include <memory>
#include "ui/CoreAliases.h"

class QLabel;
class QPushButton;
class QHBoxLayout;
class QFrame;

namespace ui {

class SortingBoardWidget;

class SortingPage : public QWidget {
    Q_OBJECT

public:
    explicit SortingPage(QWidget* parent = nullptr);

    void begin(const Puzzle& puzzle, bool lampOwned, int balance);
    SortingSession* session() const { return session_.get(); }
    SortingBoardWidget* board() const { return board_; }

    void setBalance(int balance);
    void showSaveError(const QString& error);
    void clearSaveError();

signals:
    void deliverRequested();
    void abandonRequested();
    void retrySaveRequested();

private:
    void buildUi();
    void refresh();
    void refreshCompletionChips();
    void onTubeClicked(int index);
    void undo();
    void restart();
    void setMessage(const QString& text, bool error);

    std::unique_ptr<SortingSession> session_;
    int balance_ = 0;

    QLabel* breadcrumb_ = nullptr;
    QLabel* title_ = nullptr;
    QLabel* orderBadge_ = nullptr;
    QLabel* balanceLabel_ = nullptr;
    QLabel* objectiveLabel_ = nullptr;
    QLabel* rewardLabel_ = nullptr;
    QLabel* baseRewardHint_ = nullptr;
    QLabel* tipRewardHint_ = nullptr;
    QWidget* preferencePanel_ = nullptr;
    QLabel* preferenceStatus_ = nullptr;
    QLabel* preferenceDetail_ = nullptr;
    QLabel* completionSummary_ = nullptr;
    QWidget* chipContainer_ = nullptr;
    QHBoxLayout* chipLayout_ = nullptr;
    QLabel* messageLabel_ = nullptr;
    QPushButton* retryButton_ = nullptr;
    QPushButton* undoButton_ = nullptr;
    QPushButton* restartButton_ = nullptr;
    QPushButton* abandonButton_ = nullptr;
    QPushButton* deliverButton_ = nullptr;
    SortingBoardWidget* board_ = nullptr;
};

}  // namespace ui
