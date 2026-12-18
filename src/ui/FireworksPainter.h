#pragma once

#include "core/Board.h"

#include <QPainterPath>
#include <QImage>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QVector>

#include <vector>

class QPainter;

namespace ui {

/// One firework of a show: colour, shape, optional text and a normalized
/// position hint.  The pixel centre is derived per canvas size so the whole
/// burst always fits.
struct FireworkShot {
    fireworks::Color color = fireworks::Color::None;
    fireworks::FireworkShape shape = fireworks::FireworkShape::Circle;
    QString text;
    qreal x = 0.5;
    qreal y = 0.42;
    int startMs = -1;
    unsigned effectSeed = 0;
    qreal scale = 1;
    static constexpr int formedMs = 550, holdEndMs = 1800;
    int riseMs() const { return lettering() ? 200 : 190; }
    int durationMs() const { return lettering() ? 2600 : 1450; }
    qreal progress(int age) const {
        return qreal(age - riseMs()) / (durationMs() - riseMs());
    }
    bool lettering() const {
        return shape == fireworks::FireworkShape::Text || shape == fireworks::FireworkShape::Letter;
    }
};

struct ShowArrangement {
    std::vector<FireworkShot> shots;
    bool lakeside = false;
    bool festival = false;
};

struct BurstGeometry {
    QRectF canvas;
    QPointF center;
    qreal radius = 0.0;
    qreal waterline = 0.0;  // 0 when there is no lake
};

/// Targets sampled for one burst, in absolute canvas coordinates.  The widget
/// caches this per active burst so text glyph outlines are only built once.
struct BurstTargets {
    QVector<QPointF> points;
    QPainterPath textPath;
    struct Motion { qreal phase, speed, lifetime; };
    QVector<Motion> motion;
    QImage glow;
    qreal spacing = 1;
};

/// Builds a show from the completion order and the per-tube shapes.  A
/// `Default` shape falls back to a round burst.  Positions come from a seeded
/// random safe area and consecutive shots are staggered.
ShowArrangement planShow(const std::vector<fireworks::Color>& colors,
                         const std::vector<fireworks::FireworkShape>& shapes,
                         const QString& customText, bool lakeside,
                         unsigned int seed, const QString& letter = {}, bool festival = false);
/// Builds a show where every lettering shot carries its own phrase.
ShowArrangement planShowWithTexts(
    const std::vector<fireworks::Color>& colors,
    const std::vector<fireworks::FireworkShape>& shapes,
    const std::vector<QString>& texts, bool lakeside, unsigned int seed,
    bool festival = false);

/// Converts a shot's normalized position to pixels, clamping the centre so the
/// subject stays fully inside the sky area for the given canvas.
BurstGeometry burstGeometry(const FireworkShot& shot, const QSizeF& canvas,
                            bool lakeside, qreal radiusFraction = 0.24);

BurstTargets buildTargets(const FireworkShot& shot,
                          const BurstGeometry& geometry, qreal dpr = 1);

void paintNightSky(QPainter& painter, const QRectF& canvas);
void paintWater(QPainter& painter, const BurstGeometry& geometry);
void paintRise(QPainter& painter, const BurstGeometry& geometry,
               const FireworkShot& shot);
void paintBurst(QPainter& painter, const BurstGeometry& geometry,
                const FireworkShot& shot, const BurstTargets& targets,
                qreal progress);
void paintReflection(QPainter& painter, const BurstGeometry& geometry,
                     const FireworkShot& shot, const BurstTargets& targets,
                     qreal progress);

/// Glyph outline samples for a text firework, relative to `area.center()`.
QVector<QPointF> textOutlineTargets(const QString& text, const QRectF& area,
                                    int sampleCount);
bool hasDisplayableTextOutline(const QString& text);

}  // namespace ui
