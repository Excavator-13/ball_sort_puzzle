#include "ui/SortingBoardWidget.h"

#include "ui/Theme.h"

#include <QEasingCurve>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QPainterPath>
#include <QRadialGradient>

#include <algorithm>
#include <cmath>

namespace ui {
namespace {

constexpr int kCompletionDurationMs = 620;

QPainterPath roundedTubePath(const QRectF& rect, qreal radius) {
    QPainterPath path;
    path.addRoundedRect(rect, radius, radius);
    return path;
}

QPainterPath triangleMarker(const QPointF& center, qreal size) {
    QPainterPath path;
    path.moveTo(center.x() - size, center.y() - size);
    path.lineTo(center.x() + size, center.y() - size);
    path.lineTo(center.x(), center.y() + size * 0.55);
    path.closeSubpath();
    return path;
}

QRectF fireworkBody(const QRectF& tube) {
    const qreal width = tube.width() * 0.56;
    // A slightly taller body keeps narrow ten-tube layouts readable and leaves
    // room for the per-tube shape selector above the tube centre.
    const qreal bodyHeight = std::min(tube.height() * 0.40, width * 4.5);
    const qreal stickLength = tube.height() * 0.20;
    return QRectF(tube.center().x() - width / 2.0,
                  tube.bottom() - stickLength - bodyHeight, width, bodyHeight);
}

qreal fireworkTipY(const QRectF& body) {
    return body.top() - body.width() * 0.58;
}

void paintUnlitFirework(QPainter& painter, const QRectF& tube, const QColor& color,
                        bool redGold, bool paper) {
    const QRectF body = fireworkBody(tube);
    const qreal width = body.width();

    painter.setPen(QPen(QColor(0xC7, 0x99, 0x66), width * 0.07, Qt::SolidLine,
                       Qt::RoundCap));
    painter.drawLine(QPointF(body.center().x(), body.bottom() - 2.0),
                     QPointF(body.center().x(), tube.bottom()));

    if (redGold) {
        // Red-gold festival wrapper: the deep red and gold paper stay readable
        // while a wide band keeps the original firework colour identifiable.
        QLinearGradient wrapper(body.topLeft(), body.topRight());
        wrapper.setColorAt(0.0, QColor(0x6E, 0x13, 0x10));
        wrapper.setColorAt(0.28, QColor(0xB8, 0x2A, 0x1F));
        wrapper.setColorAt(0.58, QColor(0xE8, 0xB4, 0x4C));
        wrapper.setColorAt(0.82, QColor(0xB8, 0x2A, 0x1F));
        wrapper.setColorAt(1.0, QColor(0x6E, 0x13, 0x10));
        painter.setPen(QPen(QColor(0xFF, 0xD9, 0x8A), 1.4));
        painter.setBrush(wrapper);
        painter.drawRoundedRect(body, 4.0, 4.0);

        const QRectF band(body.left(), body.top() + body.height() * 0.34,
                          body.width(), body.height() * 0.30);
        QLinearGradient colorBand(band.topLeft(), band.bottomLeft());
        colorBand.setColorAt(0.0, color.lighter(135));
        colorBand.setColorAt(0.55, color);
        colorBand.setColorAt(1.0, color.darker(125));
        painter.setPen(QPen(QColor(0xFF, 0xE6, 0xA8), 1.0));
        painter.setBrush(colorBand);
        painter.drawRect(band);

        painter.setPen(QPen(QColor(0xFF, 0xD9, 0x8A, 170), 0.9));
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(QPointF(body.left(), body.top() + body.height() * 0.78),
                         QPointF(body.right(), body.top() + body.height() * 0.78));
        painter.drawLine(QPointF(body.left(), body.top() + body.height() * 0.18),
                         QPointF(body.right(), body.top() + body.height() * 0.18));
    } else {
        QLinearGradient wrapper(body.topLeft(), body.topRight());
        wrapper.setColorAt(0.0, color.darker(155));
        wrapper.setColorAt(0.33, color.lighter(130));
        wrapper.setColorAt(1.0, color.darker(120));
        painter.setPen(QPen(color.lighter(165), 1.3));
        painter.setBrush(wrapper);
        painter.drawRoundedRect(body, 4.0, 4.0);
    }

    QPainterPath cap;
    cap.moveTo(body.left() - width * 0.10, body.top());
    cap.lineTo(body.center().x(), fireworkTipY(body));
    cap.lineTo(body.right() + width * 0.10, body.top());
    cap.closeSubpath();
    painter.setBrush(redGold ? QColor(0xF2, 0xC1, 0x62) : color.lighter(145));
    painter.drawPath(cap);
    if (paper) painter.drawPixmap(body.toRect(), QPixmap(":/assets/paper.png"));

    painter.setPen(Qt::NoPen);
    if (!redGold) {
        painter.setBrush(QColor(255, 229, 178, 195));
        painter.drawRect(QRectF(body.left(), body.top() + body.height() * 0.19,
                                body.width(), body.height() * 0.08));
    }
}

void paintWoodPanel(QPainter& painter, const QRectF& rect) {
    QLinearGradient board(rect.topLeft(), rect.bottomLeft());
    board.setColorAt(0.0, QColor(0x4A, 0x2E, 0x1D));
    board.setColorAt(0.45, QColor(0x35, 0x1F, 0x14));
    board.setColorAt(1.0, QColor(0x24, 0x14, 0x0D));
    painter.setPen(QPen(QColor(0x7A, 0x4C, 0x2E), 1.0));
    painter.setBrush(board);
    painter.drawRoundedRect(rect, 20, 20);

    // Long, slightly wavy grain lines keep the balls and highlights readable.
    for (int line = 0; line < 17; ++line) {
        const qreal baseY = rect.top() + rect.height() * (line + 0.5) / 17.0;
        const qreal amplitude = 1.2 + (line % 4) * 0.9;
        QPainterPath path;
        path.moveTo(rect.left() + 14.0, baseY);
        const int segments = 14;
        for (int segment = 1; segment <= segments; ++segment) {
            const qreal x = rect.left() + 14.0 +
                            (rect.width() - 28.0) * segment / segments;
            const qreal y = baseY + std::sin(segment * 0.9 + line * 1.7) * amplitude;
            path.lineTo(x, y);
        }
        QColor grain(0x9A, 0x63, 0x39, 20 + (line % 5) * 6);
        painter.setPen(QPen(grain, (line % 3 == 0) ? 1.5 : 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
    }
}

}  // namespace

SortingBoardWidget::SortingBoardWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(600, 500);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCursor(Qt::PointingHandCursor);
    setAccessibleName(QStringLiteral("彩球分拣盘面"));

    moveAnimation_.setDuration(270);
    moveAnimation_.setEasingCurve(QEasingCurve::OutCubic);
    connect(&moveAnimation_, &QVariantAnimation::valueChanged, this,
            [this](const QVariant& value) {
                moveProgress_ = value.toReal();
                update();
            });
    connect(&moveAnimation_, &QVariantAnimation::finished, this,
            &SortingBoardWidget::finishMoveAnimation);

    completionClock_.start();
    completionTimer_.setInterval(16);
    connect(&completionTimer_, &QTimer::timeout, this, [this]() {
        const qint64 now = completionClock_.elapsed();
        completionEffects_.erase(
            std::remove_if(completionEffects_.begin(), completionEffects_.end(),
                           [now](const CompletionEffect& effect) {
                               return now - effect.startedAt >= kCompletionDurationMs;
                           }),
            completionEffects_.end());
        if (completionEffects_.empty()) {
            completionTimer_.stop();
        }
        update();
    });
}

void SortingBoardWidget::setSession(SortingSession* session) {
    session_ = session;
    clearAnimations();
    update();
}

void SortingBoardWidget::setLampOwned(bool owned) {
    if (lamp_ == owned) {
        return;
    }
    lamp_ = owned;
    update();
    emit fireworkAnchorsChanged();
}

void SortingBoardWidget::setWoodOwned(bool owned) {
    if (wood_ == owned) {
        return;
    }
    wood_ = owned;
    update();
}

void SortingBoardWidget::setRedGoldWrapper(bool owned) {
    if (redGold_ == owned) {
        return;
    }
    redGold_ = owned;
    update();
}

void SortingBoardWidget::refresh() { update(); }

void SortingBoardWidget::clearAnimations() {
    moveAnimation_.stop();
    completionTimer_.stop();
    completionEffects_.clear();
    moveAnimating_ = false;
    moveFrom_ = -1;
    moveTo_ = -1;
    moveColor_ = Color::None;
    moveProgress_ = 0.0;
    pendingCompletionColor_ = Color::None;
    update();
}

void SortingBoardWidget::animateMove(const MoveResult& result) {
    if (session_ == nullptr || !result.moved()) {
        update();
        return;
    }
    if (moveAnimating_) {
        moveAnimation_.stop();
        finishMoveAnimation();
    }
    moveFrom_ = result.from;
    moveTo_ = result.to;
    moveColor_ = result.movedColor;
    moveProgress_ = 0.0;
    moveAnimating_ = true;
    pendingCompletionColor_ = result.completedColor;
    moveAnimation_.setStartValue(0.0);
    moveAnimation_.setEndValue(1.0);
    moveAnimation_.start();
    update();
}

void SortingBoardWidget::finishMoveAnimation() {
    moveAnimating_ = false;
    if (pendingCompletionColor_ != Color::None) {
        completionEffects_.push_back(
            {moveTo_, pendingCompletionColor_, completionClock_.elapsed()});
        pendingCompletionColor_ = Color::None;
        if (!completionTimer_.isActive()) {
            completionTimer_.start();
        }
    }
    update();
    emit fireworkAnchorsChanged();
}

SortingBoardWidget::Layout SortingBoardWidget::computeLayout() const {
    Layout layout;
    const int count =
        session_ == nullptr ? 0 : static_cast<int>(session_->tubes().size());
    if (count == 0) {
        return layout;
    }

    layout.lampRect = (lamp_ || lantern_) ? QRectF(width() / 2.0 - 158, 8, 316, 58) : QRectF();
    const qreal top = (lamp_ || lantern_) ? 82.0 : 20.0;
    const qreal bottom = std::max<qreal>(top + 240.0, height() - 26.0);
    layout.boardArea = QRectF(26.0, top, width() - 52.0, bottom - top);

    const bool crowded = count > 8;
    const qreal gap = crowded
                          ? std::clamp(layout.boardArea.width() * 0.012, 8.0, 16.0)
                          : std::clamp(layout.boardArea.width() * 0.024, 14.0, 30.0);
    const qreal maxTubeWidth = count <= 3 ? 148.0 : 106.0;
    qreal tubeWidth =
        std::min(maxTubeWidth,
                 (layout.boardArea.width() - gap * (count - 1)) / count);
    tubeWidth = std::max<qreal>(tubeWidth, crowded ? 36.0 : 46.0);
    qreal tubeHeight = std::min<qreal>(layout.boardArea.height() - 34.0, 430.0);
    tubeHeight = std::max<qreal>(tubeHeight, 230.0);

    const qreal totalWidth = tubeWidth * count + gap * (count - 1);
    const qreal left = layout.boardArea.center().x() - totalWidth / 2.0;
    layout.baseline = layout.boardArea.bottom() - 4.0;

    layout.tubes.reserve(static_cast<std::size_t>(count));
    for (int index = 0; index < count; ++index) {
        const qreal x = left + index * (tubeWidth + gap);
        layout.tubes.emplace_back(x, layout.baseline - tubeHeight, tubeWidth,
                                  tubeHeight);
    }

    layout.ballRadius =
        std::min(tubeWidth * 0.325, (tubeHeight - 20.0) / 8.6);
    layout.ballSpacing = (tubeHeight - 18.0) / 4.0;
    return layout;
}

QPointF SortingBoardWidget::ballCenter(const Layout& layout, int tubeIndex, int slot) const {
    if (tubeIndex < 0 || tubeIndex >= static_cast<int>(layout.tubes.size())) {
        return QPointF();
    }
    const QRectF& tube = layout.tubes[static_cast<std::size_t>(tubeIndex)];
    return QPointF(tube.center().x(),
                   tube.bottom() - 9.0 - layout.ballRadius -
                       static_cast<qreal>(slot) * layout.ballSpacing);
}

QPoint SortingBoardWidget::tubeCenter(int index) const {
    const Layout layout = computeLayout();
    if (index < 0 || index >= static_cast<int>(layout.tubes.size())) {
        return QPoint();
    }
    return layout.tubes[static_cast<std::size_t>(index)].center().toPoint();
}

QRect SortingBoardWidget::shapeSelectorRect(int index) const {
    if (!visuallyComplete(index)) {
        return {};
    }

    const Layout layout = computeLayout();
    const QRectF& tube = layout.tubes[static_cast<std::size_t>(index)];
    const QRectF body = fireworkBody(tube);
    const int width = std::min(110, qRound(tube.width()));
    constexpr int height = 26;
    return QRect(qRound(tube.center().x() - width / 2.0),
                 qRound(fireworkTipY(body)) - height - 8, width, height);
}

void SortingBoardWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    emit fireworkAnchorsChanged();
}

int SortingBoardWidget::tubeAt(const QPoint& position) const {
    if (session_ == nullptr) {
        return -1;
    }
    const Layout layout = computeLayout();
    for (int index = 0; index < static_cast<int>(layout.tubes.size()); ++index) {
        const QRectF hit = layout.tubes[static_cast<std::size_t>(index)]
                               .adjusted(-8, -16, 8, 16);
        if (hit.contains(position)) {
            return index;
        }
    }
    return -1;
}

QSize SortingBoardWidget::sizeHint() const { return QSize(720, 600); }

bool SortingBoardWidget::visuallyComplete(int index) const {
    if (session_ == nullptr || !session_->isTubeComplete(index)) {
        return false;
    }
    // While a ball is flying into the tube, keep showing the balls so the
    // moving ball has somewhere to land; the burst starts right afterwards.
    if (moveAnimating_ && moveTo_ == index) {
        return false;
    }
    return true;
}

void SortingBoardWidget::paintBall(QPainter& painter, const QPointF& center,
                                   qreal radius, Color color,
                                   bool selected) const {
    if (selected) {
        QColor halo = ballColor(color);
        halo.setAlphaF(0.28);
        painter.setPen(Qt::NoPen);
        painter.setBrush(halo);
        painter.drawEllipse(center, radius * 1.42, radius * 1.42);
    }

    QRadialGradient gradient(center - QPointF(radius * 0.36, radius * 0.42),
                             radius * 1.55);
    gradient.setColorAt(0.0, ballColor(color).lighter(165));
    gradient.setColorAt(0.42, ballColor(color));
    gradient.setColorAt(0.82, ballColor(color).darker(125));
    gradient.setColorAt(1.0, ballShadow(color));
    painter.setPen(Qt::NoPen);
    painter.setBrush(gradient);
    painter.drawEllipse(center, radius, radius);

    QColor rim = ballShadow(color);
    rim.setAlphaF(0.7);
    painter.setPen(QPen(rim, 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(center, radius - 0.5, radius - 0.5);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 190));
    painter.drawEllipse(center - QPointF(radius * 0.30, radius * 0.40),
                        radius * 0.24, radius * 0.16);
    painter.setBrush(QColor(255, 255, 255, 55));
    painter.drawEllipse(center + QPointF(radius * 0.24, radius * 0.30),
                        radius * 0.16, radius * 0.10);

    if (selected) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(0xFF, 0xD2, 0x7A), 2.6));
        painter.drawEllipse(center, radius + 3.0, radius + 3.0);
    }
}

void SortingBoardWidget::paintTube(QPainter& painter, const Layout& layout,
                                   int index) {
    const QRectF tube = layout.tubes[static_cast<std::size_t>(index)];
    const Tube& balls = session_->tubes()[static_cast<std::size_t>(index)];
    const qreal radius = layout.ballRadius;
    const qreal corner = tube.width() * 0.34;

    // Metal holder ring and base, sitting on the wooden counter.
    QLinearGradient metal(QPointF(tube.center().x(), layout.baseline - 4.0),
                          QPointF(tube.center().x(), layout.baseline + 18.0));
    metal.setColorAt(0.0, QColor(0xC9, 0xB4, 0x9B));
    metal.setColorAt(0.35, QColor(0x79, 0x63, 0x52));
    metal.setColorAt(1.0, QColor(0x3A, 0x2A, 0x21));
    painter.setPen(QPen(QColor(0xF0, 0xDA, 0xC0, 80), 1.0));
    painter.setBrush(metal);
    painter.drawEllipse(QPointF(tube.center().x(), layout.baseline + 6.0),
                        tube.width() * 0.56, 7.0);
    painter.setBrush(QColor(0x2A, 0x1B, 0x15));
    painter.drawEllipse(QPointF(tube.center().x(), layout.baseline + 2.5),
                        tube.width() * 0.46, 4.0);

    if (visuallyComplete(index)) {
        paintUnlitFirework(painter, tube, ballColor(balls.front()), redGold_, paper_);
        return;
    }

    const bool isTarget =
        session_->selected() >= 0 && session_->isLegalTarget(session_->selected(), index);
    const bool isSelected = session_->selected() == index;

    if (isTarget) {
        for (int ring = 3; ring >= 1; --ring) {
            painter.setPen(QPen(QColor(0x7F, 0xE0, 0xB0, 20 * ring), ring * 2.2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(tube.adjusted(-ring * 2.0, -ring * 2.0,
                                                  ring * 2.0, ring * 2.0),
                                    corner + ring, corner + ring);
        }
        painter.setPen(QPen(QColor(0x7F, 0xE0, 0xB0, 220), 2.2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(tube.adjusted(-6, -6, 6, 6), corner + 4, corner + 4);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0x7F, 0xE0, 0xB0));
        painter.drawPath(triangleMarker(QPointF(tube.center().x(), tube.top() - 16.0), 7.0));
    } else if (isSelected) {
        for (int ring = 3; ring >= 1; --ring) {
            painter.setPen(QPen(QColor(0xFF, 0xD2, 0x7A, 24 * ring), ring * 2.2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(tube.adjusted(-ring * 2.0, -ring * 2.0,
                                                  ring * 2.0, ring * 2.0),
                                    corner + ring, corner + ring);
        }
        painter.setPen(QPen(QColor(0xFF, 0xD2, 0x7A, 230), 2.4));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(tube.adjusted(-6, -6, 6, 6), corner + 4, corner + 4);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0xFF, 0xD2, 0x7A));
        painter.drawPath(triangleMarker(QPointF(tube.center().x(), tube.top() - 16.0), 7.0));
    }

    // Glass body.
    QLinearGradient glass(tube.topLeft(), tube.topRight());
    glass.setColorAt(0.0, QColor(255, 255, 255, 16));
    glass.setColorAt(0.18, QColor(255, 255, 255, 5));
    glass.setColorAt(0.5, QColor(255, 255, 255, 18));
    glass.setColorAt(0.82, QColor(255, 255, 255, 5));
    glass.setColorAt(1.0, QColor(255, 255, 255, 16));
    painter.setPen(Qt::NoPen);
    painter.setBrush(glass);
    painter.drawRoundedRect(tube, corner, corner);

    painter.save();
    painter.setClipPath(roundedTubePath(tube, corner));
    for (int ballIndex = 0; ballIndex < static_cast<int>(balls.size()); ++ballIndex) {
        if (moveAnimating_ && index == moveTo_ &&
            ballIndex == static_cast<int>(balls.size()) - 1) {
            continue;  // the moved ball is painted as a flying overlay
        }
        const bool selected =
            isSelected && ballIndex == static_cast<int>(balls.size()) - 1;
        paintBall(painter, ballCenter(layout, index, ballIndex), radius,
                  balls[static_cast<std::size_t>(ballIndex)], selected);
    }
    painter.restore();

    // Glass outline and top rim.
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QColor(255, 246, 235, 92), 2.0));
    painter.drawRoundedRect(tube, corner, corner);
    painter.setPen(QPen(QColor(255, 255, 255, 45), 1.0));
    painter.drawEllipse(QRectF(tube.left() + 4.0, tube.top() + 1.0,
                               tube.width() - 8.0, 9.0));

    // Long, soft glass highlight down the left side.
    QLinearGradient sheen(tube.topLeft(), QPointF(tube.left(), tube.bottom()));
    sheen.setColorAt(0.0, QColor(255, 255, 255, 60));
    sheen.setColorAt(0.45, QColor(255, 255, 255, 8));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 30));
    painter.setPen(QPen(QBrush(sheen), 3.0, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(tube.left() + 9.0, tube.top() + 18.0),
                     QPointF(tube.left() + 9.0, tube.bottom() - 16.0));
}

void SortingBoardWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Board panel: the wood workbench replays the shop's material upgrade.
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    if (workshop_) {
        painter.drawPixmap(rect(), QPixmap(":/assets/workshop.png"));
    } else if (wood_) {
        paintWoodPanel(painter, QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5));
    } else {
        QLinearGradient background(0, 0, 0, height());
        background.setColorAt(0.0, QColor(0x1D, 0x12, 0x10));
        background.setColorAt(0.7, QColor(0x18, 0x0F, 0x0D));
        background.setColorAt(1.0, QColor(0x14, 0x0C, 0x0A));
        painter.setPen(QPen(QColor(0x3D, 0x2A, 0x22), 1.0));
        painter.setBrush(background);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 20, 20);
    }

    if (lantern_) painter.drawPixmap(computeLayout().lampRect.toRect(), QPixmap(":/assets/lantern.png"));
    if (lamp_) {
        paintLampSign(painter, computeLayout().lampRect, false);

    }

    if (session_ == nullptr) {
        return;
    }

    const Layout layout = computeLayout();
    if (layout.tubes.empty()) {
        return;
    }

    // Warm glow behind the tubes.
    QRadialGradient glow(QPointF(width() / 2.0, layout.baseline - 120.0),
                         width() * 0.55);
    glow.setColorAt(0.0, QColor(0xF3, 0xB3, 0x5B, 20));
    glow.setColorAt(1.0, QColor(0xF3, 0xB3, 0x5B, 0));
    painter.setPen(Qt::NoPen);
    painter.setBrush(glow);
    painter.drawEllipse(QPointF(width() / 2.0, layout.baseline - 130.0),
                        width() * 0.55, height() * 0.45);

    // Wooden counter.
    const QRectF counter(20.0, layout.baseline - 10.0, width() - 40.0, 42.0);
    QLinearGradient wood(counter.topLeft(), counter.bottomLeft());
    wood.setColorAt(0.0, QColor(0x3C, 0x26, 0x1B));
    wood.setColorAt(0.5, QColor(0x2C, 0x1A, 0x13));
    wood.setColorAt(1.0, QColor(0x1F, 0x12, 0x0E));
    painter.setPen(QPen(QColor(0x5C, 0x3B, 0x27), 1.0));
    painter.setBrush(wood);
    painter.drawRoundedRect(counter, 8, 8);
    painter.setPen(QPen(QColor(0x8A, 0x5C, 0x3B, 35), 1.0));
    for (int line = 0; line < 3; ++line) {
        const qreal y = counter.top() + 10.0 + line * 8.0;
        painter.drawLine(QPointF(counter.left() + 28.0, y),
                         QPointF(counter.right() - 28.0, y));
    }

    for (int index = 0; index < static_cast<int>(layout.tubes.size()); ++index) {
        paintTube(painter, layout, index);
    }

    // Flying ball overlay.
    if (moveAnimating_ && moveFrom_ >= 0 && moveTo_ >= 0) {
        const QPointF start =
            ballCenter(layout, moveFrom_,
                       static_cast<int>(session_->tubes()[static_cast<std::size_t>(moveFrom_)].size()));
        const QPointF end =
            ballCenter(layout, moveTo_,
                       static_cast<int>(session_->tubes()[static_cast<std::size_t>(moveTo_)].size()) - 1);
        const qreal t = std::clamp(moveProgress_, 0.0, 1.0);
        const qreal eased = 1.0 - std::pow(1.0 - t, 3.0);
        QPointF position(start.x() + (end.x() - start.x()) * eased,
                         start.y() + (end.y() - start.y()) * eased);
        position.ry() -= std::sin(kPi * t) * 46.0;
        paintBall(painter, position, layout.ballRadius, moveColor_, false);
    }

    // Completion flash ring.
    const qint64 now = completionClock_.elapsed();
    for (const auto& effect : completionEffects_) {
        const QRectF tube = layout.tubes[static_cast<std::size_t>(effect.tube)];
        const qreal progress = std::clamp(
            static_cast<qreal>(now - effect.startedAt) / kCompletionDurationMs, 0.0, 1.0);
        const qreal t = progress * (2.0 - progress);
        QColor ring = ballColor(effect.color);
        ring.setAlphaF(0.55 * (1.0 - t));
        painter.setPen(QPen(ring, 3.0 + 5.0 * (1.0 - t)));
        painter.setBrush(Qt::NoBrush);
        const qreal expand = 16.0 * t;
        painter.drawRoundedRect(tube.adjusted(-expand, -expand, expand, expand),
                                tube.width() * 0.4 + expand,
                                tube.width() * 0.4 + expand);
    }
}

void SortingBoardWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        const int index = tubeAt(event->position().toPoint());
        if (index >= 0) {
            emit tubeClicked(index);
        }
    }
    QWidget::mousePressEvent(event);
}

void SortingBoardWidget::mouseMoveEvent(QMouseEvent* event) {
    const int index = tubeAt(event->position().toPoint());
    setCursor(index >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
    QWidget::mouseMoveEvent(event);
}

void SortingBoardWidget::leaveEvent(QEvent* event) {
    setCursor(Qt::ArrowCursor);
    QWidget::leaveEvent(event);
}

}  // namespace ui
