#include "ui/FireworksPainter.h"

#include "ui/Theme.h"

#include <QGlyphRun>
#include <QLinearGradient>
#include <QPainter>
#include <QRadialGradient>
#include <QTextLayout>

#include <algorithm>
#include <cmath>
#include <random>

namespace ui {
namespace {

qreal clamp01(qreal value) { return std::clamp(value, 0.0, 1.0); }

QPainterPath buildTextPath(const QString& text, const QRectF& area) {
    if (text.isEmpty() || area.width() <= 1.0 || area.height() <= 1.0) {
        return QPainterPath();
    }

    QFont probeFont = displayFont(100, QFont::Bold);
    QPainterPath probe;
    probe.addText(0, 0, probeFont, text);
    const QRectF probeBounds = probe.boundingRect();
    if (probeBounds.width() <= 0.0 || probeBounds.height() <= 0.0) {
        return QPainterPath();
    }

    const qreal scale = std::min(area.width() / probeBounds.width(),
                                 area.height() / probeBounds.height());
    QPainterPath path = QTransform::fromScale(scale, scale).map(probe);
    // Font contours can overlap within a stroke. Preserve their winding and counters.
    path.setFillRule(Qt::WindingFill);
    const QRectF bounds = path.boundingRect();
    if (bounds.isEmpty()) {
        return QPainterPath();
    }
    path.translate(area.center().x() - bounds.center().x(),
                   area.center().y() - bounds.center().y());
    return path;
}

QPainterPath letteringPath(const FireworkShot& shot, const BurstGeometry& geometry) {
    const int length = std::clamp(int(shot.text.toUcs4().size()), 2, 6);
    const qreal height = geometry.radius * (.78 + .08 * (length - 2));
    QRectF area(0, 0, geometry.canvas.width() * .88, height);
    area.moveCenter(geometry.center);
    return buildTextPath(shot.text, area);
}

QVector<QPointF> starOutlinePoints(qreal radius, int count) {
    const int points = 5;
    QVector<QPointF> vertices;
    vertices.reserve(points * 2);
    qreal angle = -kPi / 2.0;
    const qreal step = kPi / points;
    for (int i = 0; i < points * 2; ++i) {
        const qreal length = (i % 2 == 0) ? radius : radius * 0.44;
        vertices.append(QPointF(std::cos(angle) * length, std::sin(angle) * length));
        angle += step;
    }

    QVector<QPointF> targets;
    targets.reserve(count);
    const int edges = vertices.size();
    for (int i = 0; i < count; ++i) {
        const qreal t = (static_cast<qreal>(i) / count) * edges;
        const int edge = static_cast<int>(t) % edges;
        const qreal local = t - std::floor(t);
        const QPointF from = vertices[edge];
        const QPointF to = vertices[(edge + 1) % edges];
        targets.append(from + (to - from) * local);
    }
    return targets;
}

QVector<QPointF> circlePoints(qreal radius, int count) {
    QVector<QPointF> targets;
    targets.reserve(count);
    for (int i = 0; i < count; ++i) {
        const qreal angle = (2.0 * kPi * i) / count + 0.13;
        const qreal jitter = 0.80 + 0.20 * std::sin(static_cast<qreal>(i) * 12.9898);
        const qreal length = radius * jitter;
        targets.append(QPointF(std::cos(angle) * length, std::sin(angle) * length));
    }
    return targets;
}

void paintSpark(QPainter& painter, const QPointF& center, qreal size,
                const QColor& color, qreal alpha, bool star) {
    QColor value = color;
    value.setAlphaF(clamp01(alpha));
    painter.setPen(Qt::NoPen);
    painter.setBrush(value);
    if (star) {
        QPainterPath path;
        qreal angle = -kPi / 2.0;
        for (int i = 0; i < 10; ++i) {
            const qreal radius = (i % 2 == 0) ? size : size * 0.42;
            const QPointF point(center.x() + std::cos(angle) * radius,
                                center.y() + std::sin(angle) * radius);
            if (i == 0) {
                path.moveTo(point);
            } else {
                path.lineTo(point);
            }
            angle += kPi / 5.0;
        }
        path.closeSubpath();
        painter.drawPath(path);
    } else {
        painter.drawEllipse(center, size, size);
    }
}

}  // namespace

ShowArrangement planShow(const std::vector<fireworks::Color>& colors,
                         const std::vector<fireworks::FireworkShape>& shapes,
                         const QString& customText, bool lakeside,
                         unsigned int seed, const QString& letter, bool festival) {
    std::vector<QString> texts;
    texts.reserve(colors.size());
    for (std::size_t index = 0; index < colors.size(); ++index) {
        const FireworkShape shape =
            index < shapes.size() ? shapes[index] : FireworkShape::Circle;
        if (shape == FireworkShape::Text) {
            texts.push_back(customText);
        } else if (shape == FireworkShape::Letter) {
            texts.push_back(letter);
        } else {
            texts.push_back(QString());
        }
    }
    return planShowWithTexts(colors, shapes, texts, lakeside, seed, festival);
}

ShowArrangement planShowWithTexts(
    const std::vector<fireworks::Color>& colors,
    const std::vector<fireworks::FireworkShape>& shapes,
    const std::vector<QString>& texts, bool lakeside, unsigned int seed,
    bool festival) {
    ShowArrangement arrangement;
    arrangement.lakeside = lakeside;
    arrangement.festival = festival;

    std::mt19937 rng(seed);
    for (std::size_t index = 0; index < colors.size(); ++index) {
        FireworkShot shot;
        shot.color = colors[index];
        FireworkShape shape = index < shapes.size() ? shapes[index]
                                                    : FireworkShape::Circle;
        if (shape == FireworkShape::Default) {
            shape = FireworkShape::Circle;
        }
        const QString text =
            index < texts.size() ? texts[index] : QString();
        if ((shape == FireworkShape::Text ||
             shape == FireworkShape::Letter) &&
            text.isEmpty()) {
            shape = FireworkShape::Circle;
        }
        shot.shape = shape;
        if (shot.lettering()) shot.text = text;
        shot.effectSeed = rng();
        shot.startMs = 0;
        if (index) {
            const auto& prev = arrangement.shots.back();
            const bool finale = colors.size() >= 3 && index + 2 >= colors.size();
            const int gap = shot.lettering() || prev.lettering()
                ? std::uniform_int_distribution<>(1100, 1350)(rng)
                : finale ? std::uniform_int_distribution<>(250, 500)(rng)
                : std::bernoulli_distribution(.1)(rng) ? 250
                : std::uniform_int_distribution<>(450, 900)(rng);
            shot.startMs = prev.startMs + gap;
        }
        // Maximize clearance from every active shot, shrinking only crowded bursts.
        qreal best = -1;
        for (int attempt = 0; attempt < 40; ++attempt) {
            const qreal x = attempt < 38 ? std::uniform_real_distribution<>(.20,.80)(rng)
                                         : (attempt == 38 ? .20 : .80);
            if (index && std::abs(x - arrangement.shots.back().x) < .16) continue;
            qreal room = .48;
            for (const auto& old : arrangement.shots) {
                if (shot.startMs - old.startMs < old.durationMs())
                    room = std::min(room, std::abs(old.x-x));
            }
            if (room > best) {
                best = room;
                shot.x = x;
            }
        }
        for (auto& old : arrangement.shots) {
            if (shot.startMs - old.startMs >= old.durationMs()) continue;
            const auto separation = std::abs(shot.x-old.x);
            if (shot.lettering() || old.lettering()) {
                // The phrase can span the sky. Only overlap with its falling tail.
                const int clearMs = old.lettering() && !shot.lettering()
                    ? old.holdEndMs + 1 : old.durationMs();
                shot.startMs = std::max(shot.startMs, old.startMs + clearMs);
            } else {
                const qreal scale = separation / .48;
                old.scale = std::min(old.scale, scale);
                shot.scale = std::min(shot.scale, scale);
            }
        }
        shot.y = std::uniform_real_distribution<>(lakeside ? .30 : .27, lakeside || festival ? .46 : .62)(rng);
        arrangement.shots.push_back(shot);
    }
    return arrangement;
}

BurstGeometry burstGeometry(const FireworkShot& shot, const QSizeF& canvas,
                            bool lakeside, qreal radiusFraction) {
    BurstGeometry geometry;
    const qreal width = std::max<qreal>(1.0, canvas.width());
    const qreal height = std::max<qreal>(1.0, canvas.height());
    geometry.canvas = QRectF(0, 0, width, height);
    geometry.waterline = lakeside ? height * 0.72 : 0.0;

    const qreal skyBottom = lakeside ? geometry.waterline : height;
    const qreal margin = 8.0;
    qreal radius =
        std::min(width, height) * shot.scale * std::clamp(radiusFraction, 0.12, 0.40);
    radius = std::min(radius, (width - 2.0 * margin) / 2.0);
    radius = std::min(radius, (skyBottom - 2.0 * margin) / 2.0);
    radius = std::max<qreal>(radius, 8.0);
    geometry.radius = radius;

    qreal minX = radius + margin;
    qreal maxX = width - radius - margin;
    if (maxX < minX) {
        minX = maxX = width / 2.0;
    }
    qreal minY = radius + margin;
    qreal maxY = skyBottom - radius - margin;
    if (maxY < minY) {
        minY = maxY = skyBottom / 2.0;
    }

    // Reserve the full phrase before launch so the burst stays on its launch axis.
    if (shot.lettering()) {
        const qreal halfWidth = letteringPath(shot, geometry).boundingRect().width() / 2;
        const qreal inset = std::min(width / 2, halfWidth + margin);
        minX = std::max(minX, inset);
        maxX = std::min(maxX, width - inset);
    }
    QPointF center(shot.x * width, shot.y * height);
    center.setX(std::clamp(center.x(), minX, maxX));
    center.setY(std::clamp(center.y(), minY, maxY));
    geometry.center = center;
    return geometry;
}

QVector<QPointF> textOutlineTargets(const QString& text, const QRectF& area,
                                    int sampleCount) {
    QVector<QPointF> targets;
    const QPainterPath path = buildTextPath(text, area);
    if (path.isEmpty() || sampleCount <= 0) {
        return targets;
    }
    targets.reserve(sampleCount);
    for (int i = 0; i < sampleCount; ++i) {
        const qreal percent = static_cast<qreal>(i) / sampleCount;
        targets.append(path.pointAtPercent(percent));
    }
    return targets;
}

bool hasDisplayableTextOutline(const QString& text) {
    if (buildTextPath(text, QRectF(0, 0, 180, 90)).isEmpty()) {
        return false;
    }

    QTextLayout layout(text, displayFont(100, QFont::Bold));
    layout.beginLayout();
    layout.createLine();
    layout.endLayout();
    for (const QGlyphRun& run : layout.glyphRuns()) {
        if (run.glyphIndexes().contains(0)) {
            return false;
        }
    }
    return true;
}

BurstTargets buildTargets(const FireworkShot& shot,
                          const BurstGeometry& geometry, qreal dpr) {
    BurstTargets targets;
    if (geometry.radius <= 0.0) {
        return targets;
    }

    if (shot.lettering()) {
        targets.textPath = letteringPath(shot, geometry);
        const QRectF bounds = targets.textPath.boundingRect();
        if (bounds.isEmpty()) return targets;

        // Each occupied cell contributes its nearest interior sample, even
        // when a thin stroke misses the cell centre.
        const qreal step = std::max(1.65 / dpr, bounds.height() / 31);
        targets.spacing = step;
        const int cols = qCeil(bounds.width() / step);
        const int rows = qCeil(bounds.height() / step);
        QImage mask(cols * 5, rows * 5, QImage::Format_ARGB32_Premultiplied);
        mask.fill(Qt::transparent);
        QPainter raster(&mask);
        raster.scale(5 / step, 5 / step);
        raster.translate(-bounds.topLeft());
        raster.fillPath(targets.textPath, Qt::white);
        raster.end();

        std::mt19937 rng(shot.effectSeed);
        std::uniform_real_distribution<> unit;
        for (int y = 2; y < mask.height(); y += 5) {
            for (int x = 2; x < mask.width(); x += 5) {
                int best = 9;
                QPointF sample;
                for (int j = -2; j <= 2; ++j) {
                    for (int i = -2; i <= 2; ++i) {
                        const int distance = i*i + j*j;
                        if (distance < best && mask.pixel(x+i, y+j)) {
                            sample = QPointF(x+i+.5, y+j+.5);
                            best = distance;
                        }
                    }
                }
                if (best == 9) continue;
                targets.points.append(bounds.topLeft() + sample * (step / 5));
                targets.motion.append(BurstTargets::Motion{
                    unit(rng)*2*kPi, .65 + unit(rng)*.7, .65 + unit(rng)*.35});
            }
        }
        targets.glow = QImage(32, 32, QImage::Format_ARGB32_Premultiplied);
        targets.glow.fill(Qt::transparent);
        QRadialGradient sprite(16, 16, 16);
        QColor color = ballColor(shot.color);
        sprite.setColorAt(0, shot.shape == FireworkShape::Text ? QColor(Qt::white)
                                                             : color.lighter(145));
        sprite.setColorAt(.27, color.lighter(115));
        color.setAlpha(65);
        sprite.setColorAt(.45, color);
        color.setAlpha(0);
        sprite.setColorAt(1, color);
        QPainter(&targets.glow).fillRect(targets.glow.rect(), sprite);
        return targets;
    }

    if (targets.points.isEmpty()) {
        if (shot.shape == FireworkShape::Sakura) {
            for (int i = 0; i < 100; ++i) {
                const qreal a = i * 0.062831853;
                const qreal r = geometry.radius * (.67 + .33 * std::cos(5*a));
                targets.points.append(geometry.center + QPointF(r*std::sin(a), -r*std::cos(a)));
            }
        } else if (shot.shape == FireworkShape::Star) {
            for (const QPointF& point : starOutlinePoints(geometry.radius, 58)) {
                targets.points.append(geometry.center + point);
            }
        } else {
            for (const QPointF& point : circlePoints(geometry.radius, 54)) {
                targets.points.append(geometry.center + point);
            }
        }
    }
    return targets;
}

void paintNightSky(QPainter& painter, const QRectF& canvas) {
    QRadialGradient backdrop(canvas.center(), std::max(canvas.width(), canvas.height()) * 0.78);
    backdrop.setColorAt(0.0, QColor(0x2A, 0x1B, 0x17));
    backdrop.setColorAt(0.62, QColor(0x1A, 0x11, 0x0F));
    backdrop.setColorAt(1.0, QColor(0x10, 0x0A, 0x09));
    painter.setPen(Qt::NoPen);
    painter.setBrush(backdrop);
    painter.drawRoundedRect(canvas, 16, 16);

    painter.setBrush(QColor(255, 232, 208, 58));
    for (int i = 0; i < 42; ++i) {
        const qreal x = canvas.left() + canvas.width() *
                                          (0.04 + 0.92 * std::abs(std::sin(i * 12.9898)));
        const qreal y = canvas.top() + canvas.height() *
                                         (0.04 + 0.82 * std::abs(std::sin(i * 7.233 + 1.7)));
        const qreal radius = (i % 7 == 0) ? 1.3 : 0.8;
        painter.drawEllipse(QPointF(x, y), radius, radius);
    }
}

void paintWater(QPainter& painter, const BurstGeometry& geometry) {
    if (geometry.waterline <= 0.0) {
        return;
    }
    const QRectF canvas = geometry.canvas;
    const QRectF water(canvas.left(), geometry.waterline, canvas.width(),
                       canvas.height() - geometry.waterline);

    QLinearGradient waterGradient(water.topLeft(), water.bottomLeft());
    waterGradient.setColorAt(0.0, QColor(0x24, 0x33, 0x3F));
    waterGradient.setColorAt(0.45, QColor(0x17, 0x23, 0x2D));
    waterGradient.setColorAt(1.0, QColor(0x0E, 0x15, 0x1D));
    painter.setPen(Qt::NoPen);
    painter.setBrush(waterGradient);
    painter.drawRect(water);

    // Warm horizon glow just above the water.
    QLinearGradient horizon(QPointF(canvas.center().x(), geometry.waterline - 42),
                            QPointF(canvas.center().x(), geometry.waterline));
    horizon.setColorAt(0.0, QColor(0xF3, 0xB3, 0x5B, 0));
    horizon.setColorAt(1.0, QColor(0xF3, 0xB3, 0x5B, 34));
    painter.fillRect(QRectF(canvas.left(), geometry.waterline - 42, canvas.width(), 42),
                     horizon);

    painter.setPen(QPen(QColor(0xF3, 0xB3, 0x5B, 70), 1.0));
    painter.drawLine(QPointF(canvas.left(), geometry.waterline),
                     QPointF(canvas.right(), geometry.waterline));

    // Ripples: thin horizontal lines that fade with depth.
    for (int line = 0; line < 9; ++line) {
        const qreal fraction = (line + 1) / 10.0;
        const qreal y = geometry.waterline + water.height() * fraction;
        QColor ripple(0x9C, 0xC4, 0xD4, static_cast<int>(34 * (1.0 - fraction) + 8));
        painter.setPen(QPen(ripple, 1.0));
        const qreal inset = canvas.width() * 0.06 * (line % 3);
        painter.drawLine(QPointF(canvas.left() + inset, y),
                         QPointF(canvas.right() - inset, y));
    }
}

void paintRise(QPainter& painter, const BurstGeometry& geometry,
               const FireworkShot& shot) {
    painter.save();
    const QPointF center = geometry.center;
    const qreal tailY = center.y() + geometry.radius * 0.72;
    QLinearGradient trail(QPointF(center.x(), tailY), center);
    trail.setColorAt(0.0, QColor(255, 190, 120, 0));
    trail.setColorAt(1.0, QColor(255, 214, 150, 205));
    painter.setPen(QPen(QBrush(trail), 3.0, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(center.x(), tailY), center);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 240, 205, 230));
    painter.drawEllipse(center, 3.2, 3.2);
    Q_UNUSED(shot);
    painter.restore();
}

void paintBurst(QPainter& painter, const BurstGeometry& geometry,
                const FireworkShot& shot, const BurstTargets& targets,
                qreal progress) {
    if (shot.lettering()) {
        if (targets.points.empty() || progress >= 1) return;
        const qreal spread = clamp01(progress / shot.progress(shot.formedMs));
        const qreal hold = shot.progress(shot.holdEndMs);
        const qreal fall = clamp01((progress - hold) / (1 - hold));
        const qreal opacity = painter.opacity();
        const qreal radius = targets.spacing * 1.08;
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing);
        for (int i = 0; i < targets.points.size(); ++i) {
            const auto& m = targets.motion[i];
            if (fall >= m.lifetime) continue;
            const qreal light = .82 + .18 * std::sin(m.phase + progress*22*m.speed);
            painter.setOpacity(opacity * light * (1 - fall/m.lifetime));
            const qreal travel = 1 - std::pow(1 - spread, 2 + m.speed);
            QPointF pos = geometry.center + (targets.points[i] - geometry.center)*travel;
            pos += geometry.radius * QPointF(.24*fall*std::sin(m.phase),
                                             .65*fall*fall*m.speed);
            painter.drawImage(QRectF(pos.x()-radius, pos.y()-radius,
                                     radius*2, radius*2), targets.glow);
        }

        const bool petals = shot.shape == FireworkShape::Letter;
        const QRectF bounds = targets.textPath.boundingRect();
        const qreal r = geometry.radius;
        painter.setPen(Qt::NoPen);
        painter.setBrush(petals ? QColor(255, 164, 193) : QColor(255, 190, 74));
        for (int i = 0; i < 30; ++i) {
            const qreal phase = i*2.4 + shot.effectSeed%360;
            const int flower = i / 5;
            const qreal side = flower%2 ? 1 : -1;
            const QPointF anchor(bounds.center().x() + (.4 - .4*(flower/2))*bounds.width(),
                                 bounds.center().y() + side*(bounds.height()/2 + r*.22));
            painter.save();
            painter.setOpacity(opacity*spread*(1-fall)*(.8+.2*std::sin(phase+progress*14)));
            painter.translate(geometry.center + (anchor-geometry.center)*spread +
                r*QPointF(.25*fall*std::sin(phase), fall*fall*(.7+.3*std::cos(phase))));
            painter.rotate(72*(i%5) + progress*50 + fall*i*12);
            const qreal size = r*spread;
            if (petals) {
                painter.drawEllipse(QPointF(0, -size*.065), size*.032, size*.058);
            } else {
                painter.drawEllipse(QPointF(0, -size*.09), size*.014, size*.026);
            }
            painter.restore();
        }
        painter.restore();
        return;
    }
    const qreal easedProgress = clamp01(progress);
    const qreal eased = 1.0 - std::pow(1.0 - easedProgress, 3.0);
    const QColor base = ballColor(shot.color);
    const QPointF center = geometry.center;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const qreal flash = clamp01(1.0 - easedProgress * 2.6);
    if (flash > 0.0) {
        QRadialGradient flashGradient(center, geometry.radius * 0.55 + 26.0);
        QColor flashColor = base.lighter(155);
        flashColor.setAlphaF(0.68 * flash);
        flashGradient.setColorAt(0.0, flashColor);
        flashColor.setAlphaF(0.0);
        flashGradient.setColorAt(1.0, flashColor);
        painter.setPen(Qt::NoPen);
        painter.setBrush(flashGradient);
        painter.drawEllipse(center, geometry.radius * 0.55 + 26.0,
                            geometry.radius * 0.55 + 26.0);
    }


    // Faint radial guides make the shape readable while the sparks travel.
    const qreal rayAlpha = clamp01(0.20 * (1.0 - easedProgress * 1.2));
    if (rayAlpha > 0.0 && !shot.lettering()) {
        QColor ray = base.lighter(130);
        ray.setAlphaF(rayAlpha);
        painter.setPen(QPen(ray, 1.1));
        for (int i = 0; i < targets.points.size(); i += 4) {
            painter.drawLine(center, targets.points[i]);
        }
    }

    const int count = targets.points.size();
    const qreal twinklePhase = easedProgress * 9.0;
    for (int i = 0; i < count; ++i) {
        const QPointF offset = targets.points[i] - center;
        const qreal wobble = 0.92 + 0.08 * std::sin(i * 2.37 + twinklePhase);
        QPointF position = center + offset * eased * wobble;
        position.ry() += 14.0 * eased * eased;

        const qreal twinkle = 0.72 + 0.28 * std::sin(i * 1.7 + easedProgress * 12.0);
        const qreal alpha = std::pow(1.0 - easedProgress, 1.05) * twinkle;
        const qreal size = (shot.shape == FireworkShape::Star ? 2.7 : 2.3) *
                           (1.0 - easedProgress * 0.42);
        if (alpha <= 0.02) {
            continue;
        }
        if (easedProgress > 0.05) {
            QColor trail = base.lighter(112);
            trail.setAlphaF(alpha * 0.28);
            painter.setPen(QPen(trail, std::max<qreal>(1.0, size * 0.8)));
            painter.drawLine(center + offset * std::max<qreal>(0.0, eased - 0.12),
                             position);
        }
        painter.setPen(Qt::NoPen);
        paintSpark(painter, position, size, base.lighter(118), alpha,
                   shot.shape == FireworkShape::Star);
    }

    if (shot.shape == FireworkShape::Sakura) {
        painter.save();
        painter.setOpacity(painter.opacity() * clamp01(progress*5) * clamp01((1-progress)*4));
        painter.setBrush(QColor(255, 174, 198));
        painter.setPen(Qt::NoPen);
        for (int i = 0; i < 24; ++i) {
            const double a = (shot.effectSeed % 360)*.01745 + i*2.4 + progress*.4;
            painter.save();
            painter.translate(center + geometry.radius * QPointF(.88*std::sin(a)*eased,
                .65*std::cos(a)*eased + .52*progress*progress));
            painter.rotate(i*37 + progress*150);
            painter.drawEllipse(QPointF(), geometry.radius*.026, geometry.radius*.055);
            painter.restore();
        }
        painter.restore();
    }

    QRadialGradient core(center, geometry.radius * 0.24);
    QColor coreColor = base.lighter(135);
    coreColor.setAlphaF(0.52 * std::pow(1.0 - easedProgress, 1.6));
    core.setColorAt(0.0, coreColor);
    coreColor.setAlphaF(0.0);
    core.setColorAt(1.0, coreColor);
    painter.setPen(Qt::NoPen);
    painter.setBrush(core);
    painter.drawEllipse(center, geometry.radius * 0.24, geometry.radius * 0.24);

    painter.restore();
}

void paintReflection(QPainter& painter, const BurstGeometry& geometry,
                     const FireworkShot& shot, const BurstTargets& targets,
                     qreal progress) {
    if (geometry.waterline <= 0.0) {
        return;
    }
    painter.save();
    painter.setClipRect(QRectF(geometry.canvas.left(), geometry.waterline,
                               geometry.canvas.width(),
                               geometry.canvas.height() - geometry.waterline));
    // Reflections in a lake are compressed towards the horizon instead of
    // mirrored one-to-one, otherwise a burst high in the sky would mirror far
    // below the visible water.
    const qreal kCompression = shot.lettering() ? .38 : .55;
    painter.setOpacity(0.38);
    painter.translate(0, geometry.waterline * (1.0 + kCompression));
    painter.scale(1.0, -kCompression);
    paintBurst(painter, geometry, shot, targets, progress);
    painter.restore();

    // Soften the mirror image with a water-tinted veil.
    QLinearGradient veil(QPointF(geometry.canvas.center().x(), geometry.waterline),
                         QPointF(geometry.canvas.center().x(),
                                 geometry.canvas.bottom()));
    const qreal fade = clamp01((1.0 - progress) / 0.35);
    veil.setColorAt(0.0, QColor(0x17, 0x23, 0x2D, qRound(18 * fade)));
    veil.setColorAt(1.0, QColor(0x0E, 0x15, 0x1D, qRound(80 * fade)));
    painter.save();
    painter.setClipRect(QRectF(geometry.canvas.left(), geometry.waterline,
                               geometry.canvas.width(),
                               geometry.canvas.height() - geometry.waterline));
    painter.fillRect(QRectF(geometry.canvas.left(), geometry.waterline,
                            geometry.canvas.width(),
                            geometry.canvas.height() - geometry.waterline),
                     veil);
    painter.restore();
}

}  // namespace ui
