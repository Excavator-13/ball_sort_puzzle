#pragma once

#include "core/Board.h"

#include <QElapsedTimer>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

#include <vector>
#include "ui/CoreAliases.h"

namespace ui {

/// Painted test-tube board.  The widget only reads a SortingSession; clicks are
/// forwarded as tube indices and animations are derived from the returned
/// MoveResult, so state and picture cannot drift apart.
class SortingBoardWidget : public QWidget {
    Q_OBJECT

public:
    explicit SortingBoardWidget(QWidget* parent = nullptr);

    void setSession(SortingSession* session);
    SortingSession* session() const { return session_; }
    void setLampOwned(bool owned);
    void setFestival(bool lights, bool room, bool paper) {
        lantern_ = lights;
        workshop_ = room;
        paper_ = paper;
        update();
    }
    bool lampOwned() const { return lamp_; }
    void setWoodOwned(bool owned);
    bool woodOwned() const { return wood_; }
    void setRedGoldWrapper(bool owned);
    bool redGoldWrapper() const { return redGold_; }

    void refresh();
    void animateMove(const MoveResult& result);
    void clearAnimations();

    QPoint tubeCenter(int index) const;
    QRect shapeSelectorRect(int index) const;
    int tubeAt(const QPoint& position) const;
    QSize sizeHint() const override;

signals:
    void tubeClicked(int index);
    void fireworkAnchorsChanged();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    struct Layout {
        QRectF boardArea;
        std::vector<QRectF> tubes;
        QRectF lampRect;
        qreal ballRadius = 20.0;
        qreal ballSpacing = 40.0;
        qreal baseline = 0.0;
    };

    struct CompletionEffect {
        int tube;
        Color color;
        qint64 startedAt;
    };

    Layout computeLayout() const;
    QPointF ballCenter(const Layout& layout, int tubeIndex, int slot) const;
    void paintBall(QPainter& painter, const QPointF& center, qreal radius,
                   Color color, bool selected) const;
    void paintTube(QPainter& painter, const Layout& layout, int index);
    void finishMoveAnimation();
    bool visuallyComplete(int index) const;

    SortingSession* session_ = nullptr;
    bool lantern_ = false, workshop_ = false, paper_ = false;
    bool lamp_ = false;
    bool wood_ = false;
    bool redGold_ = false;

    QVariantAnimation moveAnimation_;
    QTimer completionTimer_;
    QElapsedTimer completionClock_;
    std::vector<CompletionEffect> completionEffects_;

    bool moveAnimating_ = false;
    int moveFrom_ = -1;
    int moveTo_ = -1;
    Color moveColor_ = Color::None;
    qreal moveProgress_ = 0.0;

    Color pendingCompletionColor_ = Color::None;
};

}  // namespace ui
