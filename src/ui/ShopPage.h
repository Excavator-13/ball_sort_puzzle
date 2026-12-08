#pragma once

#include "core/Progress.h"

#include <QWidget>
#include "ui/CoreAliases.h"

class QLabel;
class QPushButton;

namespace ui {

class FireworksWidget;

class ShopPage : public QWidget {
    Q_OBJECT

public:
    explicit ShopPage(QWidget* parent = nullptr);

    void setProgress(const ProgressState& progress);
    void setMessage(const QString& text, bool error = false);
    void playStarPreview();
    void showSaveError(const QString& error);
    void clearSaveError();

signals:
    void backRequested();
    void buyRequested(const QString& itemId);
    void retrySaveRequested();

protected:
    void hideEvent(QHideEvent* event) override;

private:
    void buildUi();
    void refresh();
    QString insufficientText(const ShopItem& item) const;

    ProgressState progress_ = newProgress();
    QLabel* balanceLabel_ = nullptr;
    QLabel* lampStatus_ = nullptr;
    QLabel* starStatus_ = nullptr;
    QLabel* lampPrice_ = nullptr;
    QLabel* starPrice_ = nullptr;
    QLabel* messageLabel_ = nullptr;
    QPushButton* buyLamp_ = nullptr;
    QPushButton* buyStar_ = nullptr;
    QPushButton* previewStar_ = nullptr;
    QPushButton* retryButton_ = nullptr;
    FireworksWidget* starPreview_ = nullptr;
};

}  // namespace ui
