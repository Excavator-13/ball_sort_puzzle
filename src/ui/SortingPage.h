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

class QFrame;
class QGridLayout;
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
        bool sakura = false, sakuraEquipped = false, letter = false, letterFirst = false;
        bool starOwned = false;
        bool starEquipped = false;
        bool textOwned = false;
        std::map<std::string, std::vector<std::string>> textPhrases;

        FireworkShape defaultShape() const {
            if (sakuraEquipped) return FireworkShape::Sakura;
            return starEquipped ? FireworkShape::Star : FireworkShape::Circle;
        }
        const std::vector<std::string>& phrasesFor(const std::string& id) const;
    };

    explicit SortingPage(QWidget* parent = nullptr);

    void setSession(SortingSession* session);
    SortingSession* session() const { return session_; }
    SortingBoardWidget* board() const { return board_; }

    void setBalance(qint64 balance);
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
    void updateShapeSelectors();
    void clearShapeSelectors();
    void rebuildShapeSelectors(const std::vector<int>& tubes);
    void positionShapeSelectors();

    SortingSession* session_ = nullptr;
    Loadout loadout_;
    qint64 balance_ = 0;
    std::vector<int> configTubes_;
    std::map<int, QPushButton*> badges_;
    void openPalette(int tube);
    void refreshBadges();

    QLabel* title_ = nullptr;
    QLabel* balanceLabel_ = nullptr;
    QLabel* rewardLabel_ = nullptr;

    QCheckBox* timedCheck_ = nullptr;
    QCheckBox* orderedCheck_ = nullptr;
    QLabel* challengeLockLabel_ = nullptr;
    QLabel* timerLabel_ = nullptr;

    QWidget* timedStatusRow_ = nullptr;
    QWidget* orderStatusRow_ = nullptr;
    QLabel* orderStatus_ = nullptr;
    QLabel* orderDetail_ = nullptr;

    QWidget* completionPanel_ = nullptr;
    QGridLayout* chipLayout_ = nullptr;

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
