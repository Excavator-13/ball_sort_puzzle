#pragma once

#include "core/Progress.h"

#include <QWidget>

#include <map>
#include <string>
#include "ui/CoreAliases.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QFrame;

namespace ui {

class FireworksWidget;

class ShopPage : public QWidget {
    Q_OBJECT

public:
    explicit ShopPage(QWidget* parent = nullptr);

    void setProgress(const ProgressState& progress);
    void setMessage(const QString& text, bool error = false);
    void showSaveError(const QString& error);
    void showEquipSaveError(const QString& error);
    void clearSaveError();

    /// Free trials; they never change ownership or equipment.
    void playStarPreview();
    void playTextPreview(const std::string& id);
    void resetPendingTextPurchase();

    const ProgressState& progress() const { return progress_; }

signals:
    void backRequested();
    void buyRequested(const QString& itemId, const QString& customText);
    void equipRequested(const QString& itemId, bool equipped);
    void retrySaveRequested();

protected:
    void hideEvent(QHideEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    struct CardState {
        std::string id;
        QLabel* status = nullptr;
        QLabel* price = nullptr;
        QPushButton* buy = nullptr;
        QPushButton* equip = nullptr;
        QPushButton* trial = nullptr;
        QLineEdit* textEdit = nullptr;
        FireworksWidget* burstPreview = nullptr;
    };

    void buildUi();
    CardState& addCard(const std::string& id, const QString& title, QWidget* preview,
                       const QString& suffix, const QString& trialObjectName,
                       bool textCard);
    void refresh();
    void refreshCard(CardState& card);
    void onBuyClicked(const std::string& id);
    QString itemName(const std::string& id) const;
    QString draftText(const std::string& id) const;
    void updateTextPreview();
    void positionOverlay(QFrame* panel);

    ProgressState progress_ = newProgress();
    std::map<std::string, CardState> cards_;
    QLabel* balanceLabel_ = nullptr;
    QFrame* notice_ = nullptr;
    QLabel* messageLabel_ = nullptr;
    QPushButton* retryButton_ = nullptr;
    QFrame* textPrompt_ = nullptr;
    QLabel* textPromptLabel_ = nullptr;
    QPushButton* textConfirmButton_ = nullptr;
    QPushButton* textCancelButton_ = nullptr;
    std::string pendingText_, pendingId_;
};

}  // namespace ui
