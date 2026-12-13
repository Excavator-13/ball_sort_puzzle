#pragma once

#include "core/Board.h"

#include <QColor>
#include <QFont>
#include <QString>
#include "ui/CoreAliases.h"

class QPainter;
class QRectF;

namespace ui {

constexpr double kPi = 3.14159265358979323846;

QColor ballColor(Color color);
QColor ballShadow(Color color);
QString colorNameZh(Color color);
QString colorHex(Color color);

QString money(int amount);
QString levelTitle(int level);
QString levelSubtitle(int level);
QString orderTypeName(OrderType type);
QString shapeName(FireworkShape shape);
QString challengeTimingName(int elapsedSeconds, int limitSeconds);

QFont displayFont(int pixelSize, int weight = QFont::Bold);
QFont bodyFont(int pixelSize, int weight = QFont::Normal);
QFont numericFont(int pixelSize, int weight = QFont::DemiBold);

QString applicationStyleSheet();

/// Shared neon "烟花铺" workbench sign.  Drawn above the board so it never
/// covers balls or legal-move highlights.
void paintLampSign(QPainter& painter, const QRectF& rect, bool compact = false);

/// A static firework burst used for completed tubes and shop previews.
void paintBurst(QPainter& painter, const QPointF& center, Color color,
                qreal radius, qreal alpha = 1.0, bool starShape = false);

}  // namespace ui
