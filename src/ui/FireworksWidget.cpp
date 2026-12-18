#include "ui/FireworksWidget.h"

#include "ui/Theme.h"

#include <QPainter>
#include <QShowEvent>

#include <algorithm>
#include <cmath>

namespace ui {
namespace {

std::vector<fireworks::FireworkShape> shapeVector(bool starShape, int count) {
    std::vector<fireworks::FireworkShape> shapes;
    shapes.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        shapes.push_back(starShape ? fireworks::FireworkShape::Star
                                   : fireworks::FireworkShape::Circle);
    }
    return shapes;
}

}  // namespace

FireworksWidget::FireworksWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(360, 220);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAttribute(Qt::WA_OpaquePaintEvent, false);

    timer_.setInterval(16);
    connect(&timer_, &QTimer::timeout, this, &FireworksWidget::tick);
}

void FireworksWidget::playArrangement(const ShowArrangement& arrangement,
                                      int intervalMs) {
    timer_.stop();
    playing_ = false;
    static_ = false;
    arrangement_ = arrangement;
    clearCaches();
    if (arrangement_.shots.empty()) {
        currentIndex_ = -1;
        update();
        return;
    }
    for (int i = 0; i < int(arrangement_.shots.size()); ++i)
        if (arrangement_.shots[i].startMs < 0)
            arrangement_.shots[i].startMs = i * std::max(400, intervalMs);
    currentIndex_ = 0;
    nextBurst_ = 1;
    playing_ = true;
    clock_.start();
    timer_.start();
    emit burstStarted(0, arrangement_.shots.front().color);
    update();
}

void FireworksWidget::playSequence(const std::vector<fireworks::Color>& colors,
                                   bool starShape, int intervalMs) {
    ShowArrangement arrangement;
    arrangement.shots.reserve(colors.size());
    const std::vector<fireworks::FireworkShape> shapes =
        shapeVector(starShape, static_cast<int>(colors.size()));
    for (std::size_t index = 0; index < colors.size(); ++index) {
        FireworkShot shot;
        shot.color = colors[index];
        shot.shape = shapes[index];
        shot.x = 0.22 + 0.14 * static_cast<qreal>(index % 5);
        shot.y = 0.30 + 0.08 * static_cast<qreal>(index % 3);
        arrangement.shots.push_back(shot);
    }
    playArrangement(arrangement, intervalMs);
}

void FireworksWidget::playSingle(fireworks::Color color,
                                 fireworks::FireworkShape shape,
                                 const QString& text, bool lakeside) {
    ShowArrangement arrangement;
    arrangement.lakeside = lakeside;
    FireworkShot shot;
    shot.color = color;
    shot.shape = shape;
    shot.text = shot.lettering() ? text : QString();
    shot.x = 0.5;
    shot.y = lakeside ? 0.38 : 0.44;
    arrangement.shots.push_back(shot);

    playArrangement(arrangement, 1400);
}

void FireworksWidget::showStatic(const ShowArrangement& arrangement) {
    timer_.stop();
    playing_ = false;
    static_ = true;
    arrangement_ = arrangement;
    currentIndex_ = arrangement_.shots.empty()
                        ? -1
                        : static_cast<int>(arrangement_.shots.size()) - 1;
    clearCaches();
    update();
}

void FireworksWidget::stopPlayback() {
    timer_.stop();
    playing_ = false;
    static_ = false;
    currentIndex_ = -1;
    nextBurst_ = 0;
    update();
}

void FireworksWidget::stop() {
    stopPlayback();
    arrangement_ = ShowArrangement();
    clearCaches();
}

void FireworksWidget::setRadiusFraction(qreal fraction) {
    radiusFraction_ = std::clamp(fraction, 0.12, 0.40);
    clearCaches();
    update();
}

void FireworksWidget::clearCaches() {
    caches_.assign(arrangement_.shots.size(), Cache());
}

const BurstTargets& FireworksWidget::targetsFor(int index,
                                                const BurstGeometry& geometry) {
    if (index < 0 || index >= static_cast<int>(caches_.size())) {
        static const BurstTargets empty;
        return empty;
    }
    Cache& cache = caches_[static_cast<std::size_t>(index)];
    if (!cache.built || cache.dpr != devicePixelRatioF()) {
        cache.dpr = devicePixelRatioF();
        cache.targets = buildTargets(arrangement_.shots[index], geometry, cache.dpr);
        cache.built = true;
    }
    return cache.targets;
}

BurstGeometry FireworksWidget::geometryAt(int index) const {
    if (index < 0 || index >= static_cast<int>(arrangement_.shots.size())) {
        return BurstGeometry();
    }
    return burstGeometry(arrangement_.shots[static_cast<std::size_t>(index)],
                         QSizeF(size()), arrangement_.lakeside, radiusFraction_);
}

void FireworksWidget::tick() {
    if (!playing_ || arrangement_.shots.empty()) {
        return;
    }
    const qint64 elapsed = clock_.elapsed();
    const int count = static_cast<int>(arrangement_.shots.size());

    while (nextBurst_ < count &&
           elapsed >= arrangement_.shots[nextBurst_].startMs) {
        currentIndex_ = nextBurst_;
        emit burstStarted(nextBurst_,
                          arrangement_.shots[static_cast<std::size_t>(nextBurst_)].color);
        ++nextBurst_;
    }

    if (std::all_of(arrangement_.shots.begin(), arrangement_.shots.end(),
                    [elapsed](const auto& shot) {
                        return elapsed >= shot.startMs + shot.durationMs();
                    })) {
        stopPlayback();
        emit sequenceFinished();
    }
    update();
}

void FireworksWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF canvas = QRectF(rect());
    if (arrangement_.festival)
        painter.drawPixmap(rect(), QPixmap(":/assets/festival.png"));
    else paintNightSky(painter, canvas);

    // The waterline only depends on the canvas and the lakeside flag.
    FireworkShot probe;
    const BurstGeometry waterGeometry =
        burstGeometry(probe, QSizeF(size()), arrangement_.lakeside, radiusFraction_);
    if (arrangement_.lakeside) {
        paintWater(painter, waterGeometry);
    }

    if (arrangement_.shots.empty()) {
        painter.setPen(QColor(246, 233, 220, 110));
        painter.setFont(bodyFont(13));
        painter.drawText(rect(), Qt::AlignCenter,
                         QStringLiteral("烟花在等待点火"));
        return;
    }

    if (!playing_ && !static_) {
        return;
    }
    const qint64 elapsed = playing_ ? clock_.elapsed() : 0;
    const int count = static_cast<int>(arrangement_.shots.size());

    for (int index = 0; index < count; ++index) {
        const FireworkShot& shot = arrangement_.shots[static_cast<std::size_t>(index)];
        const int age = static_ ? 1175 : int(elapsed - shot.startMs);
        if (age < 0 || age >= shot.durationMs()) continue;
        auto& cache = caches_[index];
        if (cache.geometry.canvas.size() != canvas.size()) {
            cache.geometry = geometryAt(index);
            cache.built = false;
        }
        const auto& geometry = cache.geometry;
        if (age < shot.riseMs()) {
            auto rise = geometry;
            if (shot.lettering()) {
                const qreal bottom = arrangement_.lakeside ? rise.waterline : canvas.height();
                rise.center.ry() += (bottom-rise.center.y())*(1-qreal(age)/shot.riseMs());
                if (arrangement_.lakeside) {
                    painter.save();
                    painter.setClipRect(QRectF(0, bottom, width(), height()-bottom));
                    painter.setOpacity(.38);
                    painter.translate(0, bottom*1.38);
                    painter.scale(1, -.38);
                    paintRise(painter, rise, shot);
                    painter.restore();
                    painter.save();
                    painter.setClipRect(QRectF(0, 0, width(), bottom));
                }
            }
            paintRise(painter, rise, shot);
            if (shot.lettering() && arrangement_.lakeside) painter.restore();
            continue;
        }
        const auto& targets = targetsFor(index, geometry);
        const qreal progress = static_ && !shot.lettering() ? .55 : shot.progress(age);
        paintBurst(painter, geometry, shot, targets, progress);
        if (arrangement_.lakeside) {
            paintReflection(painter, geometry, shot, targets, progress);
        }
    }
}

void FireworksWidget::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    update();
}

}  // namespace ui
