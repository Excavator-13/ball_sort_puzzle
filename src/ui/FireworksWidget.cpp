#include "ui/FireworksWidget.h"

#include "ui/Theme.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QShowEvent>

#include <algorithm>
#include <cmath>

namespace ui {
namespace {

qreal easeOutCubic(qreal value) {
    const qreal inverse = 1.0 - value;
    return 1.0 - inverse * inverse * inverse;
}

QPainterPath sparkStar(const QPointF& center, qreal outer, int points = 5) {
    QPainterPath path;
    const qreal inner = outer * 0.42;
    qreal angle = -kPi / 2.0;
    const qreal step = kPi / points;
    for (int i = 0; i < points * 2; ++i) {
        const qreal radius = (i % 2 == 0) ? outer : inner;
        const QPointF point(center.x() + std::cos(angle) * radius,
                            center.y() + std::sin(angle) * radius);
        if (i == 0) {
            path.moveTo(point);
        } else {
            path.lineTo(point);
        }
        angle += step;
    }
    path.closeSubpath();
    return path;
}

}  // namespace

FireworksWidget::FireworksWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(480, 280);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAttribute(Qt::WA_OpaquePaintEvent, false);

    std::uniform_real_distribution<qreal> xDistribution(0.03, 0.97);
    std::uniform_real_distribution<qreal> yDistribution(0.05, 0.85);
    for (int i = 0; i < 38; ++i) {
        skyStars_.append(QPointF(xDistribution(rng_), yDistribution(rng_)));
    }

    connect(&timer_, &QTimer::timeout, this, &FireworksWidget::tick);
    timer_.setInterval(16);
}

void FireworksWidget::playSequence(const std::vector<Color>& colors, bool starShape,
                                   int intervalMs) {
    stop();
    if (colors.empty()) {
        return;
    }
    sequence_ = colors;
    starShape_ = starShape;
    intervalMs_ = std::max(400, intervalMs);
    looping_ = false;
    playing_ = true;
    startBurst(0);
    timer_.start();
    update();
}

void FireworksWidget::playSingle(Color color, bool starShape) {
    stop();
    sequence_ = {color};
    starShape_ = starShape;
    intervalMs_ = 1400;
    looping_ = true;
    playing_ = true;
    startBurst(0);
    timer_.start();
    update();
}

void FireworksWidget::stop() {
    timer_.stop();
    sequence_.clear();
    sparks_.clear();
    playing_ = false;
    looping_ = false;
    currentIndex_ = -1;
    update();
}

void FireworksWidget::startBurst(int index) {
    sparks_.clear();
    burstClock_.restart();
    currentIndex_ = index;

    std::uniform_real_distribution<qreal> angleJitter(-0.13, 0.13);
    std::uniform_real_distribution<qreal> speedDistribution(0.45, 1.0);
    std::uniform_real_distribution<qreal> sizeDistribution(0.6, 1.5);
    std::uniform_real_distribution<qreal> twinkleDistribution(0.0, 6.28);

    const int sparkCount = starShape_ ? 42 : 52;
    for (int i = 0; i < sparkCount; ++i) {
        Spark spark;
        spark.angle = (2.0 * kPi * i) / sparkCount + angleJitter(rng_);
        spark.speed = speedDistribution(rng_);
        spark.size = sizeDistribution(rng_);
        spark.twinkle = twinkleDistribution(rng_);
        sparks_.append(spark);
    }

    emit burstStarted(index, sequence_[static_cast<std::size_t>(index)]);
}

QPointF FireworksWidget::burstCenter(int index) const {
    static const qreal xs[] = {0.30, 0.64, 0.44, 0.74, 0.54};
    static const qreal ys[] = {0.38, 0.30, 0.50, 0.38, 0.33};
    const int slot = std::max(0, index) % 5;
    return QPointF(width() * xs[slot], height() * ys[slot]);
}

void FireworksWidget::tick() {
    if (!playing_ || sequence_.empty()) {
        return;
    }
    const int nextIndex = currentIndex_ + 1;
    const bool hasNext = nextIndex < static_cast<int>(sequence_.size());
    const qint64 elapsed = burstClock_.elapsed();
    if (elapsed >= intervalMs_ && (hasNext || looping_)) {
        startBurst(hasNext ? nextIndex : 0);
    } else if (!hasNext && !looping_ && elapsed >= 1350) {
        playing_ = false;
        timer_.stop();
        emit sequenceFinished();
    }
    update();
}

void FireworksWidget::paintSpark(QPainter& painter, const QPointF& center,
                                 qreal radius, const QColor& color, qreal alpha,
                                 qreal size) const {
    QColor value = color;
    value.setAlphaF(std::clamp(alpha, 0.0, 1.0));
    painter.setPen(Qt::NoPen);
    painter.setBrush(value);
    if (starShape_) {
        painter.drawPath(sparkStar(center, size));
    } else {
        painter.drawEllipse(center, size, size);
    }
    Q_UNUSED(radius);
}

void FireworksWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // Deep night backdrop with scattered ambient stars.
    QRadialGradient backdrop(QPointF(width() * 0.5, height() * 0.42),
                             std::max(width(), height()) * 0.75);
    backdrop.setColorAt(0.0, QColor(0x2A, 0x1B, 0x17));
    backdrop.setColorAt(1.0, QColor(0x12, 0x0B, 0x09));
    painter.setPen(Qt::NoPen);
    painter.setBrush(backdrop);
    painter.drawRoundedRect(rect(), 16, 16);

    painter.setBrush(QColor(255, 232, 208, 60));
    for (int i = 0; i < skyStars_.size(); ++i) {
        const QPointF point(skyStars_[i].x() * width(), skyStars_[i].y() * height());
        const qreal radius = (i % 7 == 0) ? 1.3 : 0.8;
        painter.drawEllipse(point, radius, radius);
    }

    if (currentIndex_ < 0 || sequence_.empty()) {
        painter.setPen(QColor(246, 233, 220, 100));
        painter.setFont(bodyFont(13));
        painter.drawText(rect(), Qt::AlignCenter,
                         QStringLiteral("烟花在等待点火"));
        return;
    }

    const Color color = sequence_[static_cast<std::size_t>(
        std::min<int>(currentIndex_, static_cast<int>(sequence_.size()) - 1))];
    const QPointF center = burstCenter(currentIndex_);
    const qreal elapsed = static_cast<qreal>(burstClock_.elapsed());
    const qreal rise = std::clamp(elapsed / 190.0, 0.0, 1.0);

    if (rise < 1.0) {
        // Rising rocket trail.
        const qreal tailY = center.y() + 90.0 * (1.0 - rise);
        QLinearGradient trail(QPointF(center.x(), tailY), center);
        trail.setColorAt(0.0, QColor(255, 190, 120, 0));
        trail.setColorAt(1.0, QColor(255, 214, 150, 200));
        painter.setPen(QPen(QBrush(trail), 3.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(center.x(), tailY), center);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 240, 205, 230));
        painter.drawEllipse(center, 3.2, 3.2);
        return;
    }

    const qreal local = std::clamp((elapsed - 190.0) / 1050.0, 0.0, 1.0);
    const qreal eased = easeOutCubic(local);
    const qreal maxRadius = std::min(width(), height()) * 0.44;
    const QColor base = ballColor(color);

    // Initial flash + lingering core glow.
    const qreal flash = std::clamp(1.0 - local * 2.4, 0.0, 1.0);
    if (flash > 0.0) {
        QRadialGradient flashGradient(center, 130 * flash + 34);
        QColor flashColor = base.lighter(150);
        flashColor.setAlphaF(0.70 * flash);
        flashGradient.setColorAt(0.0, flashColor);
        flashColor.setAlphaF(0.0);
        flashGradient.setColorAt(1.0, flashColor);
        painter.setPen(Qt::NoPen);
        painter.setBrush(flashGradient);
        painter.drawEllipse(center, 130 * flash + 34, 130 * flash + 34);
    }

    // A faint set of radial rays makes the shape readable even while the
    // individual particles are still travelling outwards.
    const qreal rayAlpha = std::clamp(0.62 * (1.0 - local * 1.35), 0.0, 1.0);
    if (rayAlpha > 0.0) {
        paintBurst(painter, center, color, maxRadius * (0.35 + 0.55 * eased),
                   rayAlpha, starShape_);
    }

    QRadialGradient core(center, 14 + 22 * (1.0 - local));
    QColor coreColor = base.lighter(135);
    coreColor.setAlphaF(0.55 * (1.0 - local));
    core.setColorAt(0.0, coreColor);
    coreColor.setAlphaF(0.0);
    core.setColorAt(1.0, coreColor);
    painter.setBrush(core);
    painter.drawEllipse(center, 36 * (1.0 - local * 0.5),
                        36 * (1.0 - local * 0.5));

    for (const Spark& spark : sparks_) {
        const qreal travel = std::clamp(eased * spark.speed, 0.0, 1.0);
        const qreal distance = maxRadius * travel;
        const QPointF position(
            center.x() + std::cos(spark.angle) * distance,
            center.y() + std::sin(spark.angle) * distance + 26.0 * travel * travel);
        const qreal alpha = std::pow(1.0 - local, 1.05);
        const qreal twinkle =
            0.78 + 0.22 * std::sin(elapsed * 0.018 + spark.twinkle);
        const qreal size = (starShape_ ? 4.6 : 2.6) * spark.size *
                           (1.0 - local * 0.45) * twinkle;
        paintSpark(painter, position, distance, base.lighter(115), alpha, size);
    }

    // A soft colored halo and afterglow keep the burst visible at a distance.
    QRadialGradient halo(center, maxRadius * 0.85);
    QColor haloColor = base;
    haloColor.setAlphaF(0.16 * (1.0 - local));
    halo.setColorAt(0.0, haloColor);
    haloColor.setAlphaF(0.0);
    halo.setColorAt(1.0, haloColor);
    painter.setPen(Qt::NoPen);
    painter.setBrush(halo);
    painter.drawEllipse(center, maxRadius * 0.85, maxRadius * 0.85);

    if (local > 0.45) {
        QColor after = base;
        after.setAlphaF(0.28 * (1.0 - local));
        painter.setPen(Qt::NoPen);
        painter.setBrush(after);
        painter.drawEllipse(center, maxRadius * 0.12, maxRadius * 0.12);
    }
}

void FireworksWidget::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    update();
}

}  // namespace ui
