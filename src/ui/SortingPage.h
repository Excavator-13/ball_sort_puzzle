#pragma once

#include "core/Board.h"

#include <QWidget>

#include <map>
#include <memory>
#include <vector>
#include "ui/CoreAliases.h"

class QLabel;
class QPushButton;
class QCheckBox;
class QComboBox;
class QFrame;
class QHBoxLayout;
class QVBoxLayout;
class QTimer;

namespace ui {

class SortingBoardWidget;

/// The workbench: one fixed order with challenge toggles, countdown, per-tube
/// shape configuration and delivery.  The page only reads the SortingSession
/// owned by MainWindow; every mutation is echoed through runChanged() so the
/// window can auto-save.
class SortingPage : public QWidget {
    Q_OBJECT

public:
    struct Loadout {
        bool starOwned = false;
        bool starEquipped = false;
        bool textOwned = false;
        QString customText;

        FireworkShape defaultShape() const {
            return starEquipped ? FireworkShape::Star : FireworkShape::Circle;
        }
    };

    explicit SortingPage(QWidget* parent = nullptr);

    void setSession(SortingSession* session);
    SortingSession* session() const { return session_; }
    SortingBoardWidget* board() const { return board_; }

    void setBalance(int balance);
    void setLoadout(const Loadout& loadout);
    const Loadout& loadout() const { return loadout_; }
    void refresh();

    void showSaveError(const QString& error);
    void showAutoSaveError(const QString& error);
    void clearSaveError();
    void setMessage(const QString& text, bool error = false);

signals:
    void deliverRequested();
    void abandonRequested();
    void retrySaveRequested();
    void runChanged();
    void historyRequested();
    void shopRequested();

private:
    void buildUi();
    void refreshHeader();
    void refreshChallenges();
    void refreshTiming();
    void refreshOrderPanel();
    void refreshCompletion();
    void refreshButtons();
    void onTubeClicked(int index);
    void applyChallengeSelection();
    void undo();
    void restart();
    void updateShapeRows();
    void rebuildShapeRows(const std::vector<int>& tubes);
    std::vector<int> shapeOptions() const;
    FireworkShape shapeForComboEntry(int entry) const;

    SortingSession* session_ = nullptr;
    Loadout loadout_;
    int balance_ = 0;
    std::vector<int> configTubes_;
    std::map<int, QComboBox*> shapeCombos_;

    QLabel* breadcrumb_ = nullptr;
    QLabel* title_ = nullptr;
    QLabel* orderBadge_ = nullptr;
    QLabel* balanceLabel_ = nullptr;
    QLabel* objectiveLabel_ = nullptr;
    QLabel* rewardLabel_ = nullptr;
    QLabel* baseRewardHint_ = nullptr;
    QLabel* timingRewardHint_ = nullptr;
    QLabel* tipRewardHint_ = nullptr;

    QCheckBox* timedCheck_ = nullptr;
    QCheckBox* orderedCheck_ = nullptr;
    QLabel* timedLimitLabel_ = nullptr;
    QLabel* challengeLockLabel_ = nullptr;
    QLabel* timerLabel_ = nullptr;
    QLabel* timeoutLabel_ = nullptr;

    QWidget* orderPanel_ = nullptr;
    QLabel* orderStatus_ = nullptr;
    QLabel* orderDetail_ = nullptr;

    QLabel* completionSummary_ = nullptr;
    QWidget* chipContainer_ = nullptr;
    QHBoxLayout* chipLayout_ = nullptr;

    QWidget* shapePanel_ = nullptr;
    QVBoxLayout* shapeLayout_ = nullptr;
    QLabel* shapeEmptyLabel_ = nullptr;

    QLabel* messageLabel_ = nullptr;
    QLabel* saveErrorLabel_ = nullptr;
    QPushButton* retryButton_ = nullptr;
    QPushButton* historyButton_ = nullptr;
    QPushButton* shopButton_ = nullptr;
    QPushButton* undoButton_ = nullptr;
    QPushButton* restartButton_ = nullptr;
    QPushButton* abandonButton_ = nullptr;
    QPushButton* deliverButton_ = nullptr;

    QWidget* abandonPrompt_ = nullptr;
    QPushButton* abandonConfirmButton_ = nullptr;
    QPushButton* abandonCancelButton_ = nullptr;

    QTimer* timerRefresh_ = nullptr;
    SortingBoardWidget* board_ = nullptr;
};

}  // namespace ui
