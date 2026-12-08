#include "ui/MiniBoardWidget.h"

#include "ui/Theme.h"

#include <QPainter>
#include <QRadialGradient>

#include <algorithm>

namespace ui {

MiniBoardWidget::MiniBoardWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(132);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void MiniBoardWidget::setTubes(const std::vector<Tube>& tubes) {
    tubes_ = tubes;
    update();
}

QSize MiniBoardWidget::sizeHint() const { return QSize(260, 132); }

void MiniBoardWidget::paintEvent(QPaintEvent*) {
    if (tubes_.empty()) {
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const int count = static_cast<int>(tubes_.size());
    const qreal gap = 10.0;
    const qreal available = width() - 16.0;
    const qreal tubeWidth =
        std::clamp((available - gap * (count - 1)) / count, 12.0, 26.0);
    const qreal tubeHeight = height() - 26.0;
    const qreal totalWidth = tubeWidth * count + gap * (count - 1);
    const qreal left = (width() - totalWidth) / 2.0;
    const qreal top = 8.0;
    const qreal ballDiameter = std::min(tubeWidth * 0.78, tubeHeight / 4.9);
    const qreal ballGap = 1.2;

    for (int index = 0; index < count; ++index) {
        const qreal x = left + index * (tubeWidth + gap);
        const QRectF glass(x, top, tubeWidth, tubeHeight);

        // Stand / foot.
        painter.setPen(QPen(QColor(255, 236, 214, 60), 1.0));
        painter.setBrush(QColor(255, 220, 180, 18));
        painter.drawEllipse(QPointF(glass.center().x(), glass.bottom() + 3.0),
                            tubeWidth * 0.52, 4.0);

        // Glass body.
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 255, 255, 12));
        painter.drawRoundedRect(glass, tubeWidth * 0.32, tubeWidth * 0.32);

        const Tube& tube = tubes_[static_cast<std::size_t>(index)];
        for (std::size_t ballIndex = 0; ballIndex < tube.size(); ++ballIndex) {
            const Color color = tube[ballIndex];
            const qreal cy = glass.bottom() - 4.0 - ballDiameter / 2.0 -
                             static_cast<qreal>(ballIndex) * (ballDiameter + ballGap);
            const QPointF center(glass.center().x(), cy);
            const qreal radius = ballDiameter / 2.0;

            QRadialGradient gradient(center - QPointF(radius * 0.35, radius * 0.4),
                                     radius * 1.5);
            gradient.setColorAt(0.0, ballColor(color).lighter(155));
            gradient.setColorAt(0.55, ballColor(color));
            gradient.setColorAt(1.0, ballShadow(color));
            painter.setPen(Qt::NoPen);
            painter.setBrush(gradient);
            painter.drawEllipse(center, radius, radius);

            painter.setBrush(QColor(255, 255, 255, 170));
            painter.drawEllipse(center - QPointF(radius * 0.32, radius * 0.38),
                                radius * 0.22, radius * 0.15);
        }

        // Glass outline on top of the balls.
        painter.setPen(QPen(QColor(255, 246, 235, 80), 1.1));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(glass, tubeWidth * 0.32, tubeWidth * 0.32);
    }
}

}  // namespace ui
