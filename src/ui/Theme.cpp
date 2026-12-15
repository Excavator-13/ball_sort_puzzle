#include "ui/Theme.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QStringList>

#include <cmath>

namespace ui {
namespace {

QColor brighten(QColor color, int amount) {
    color.setRed(qMin(255, color.red() + amount));
    color.setGreen(qMin(255, color.green() + amount));
    color.setBlue(qMin(255, color.blue() + amount));
    return color;
}

QPainterPath starPath(const QPointF& center, qreal outer, qreal inner, int points,
                      qreal rotationDegrees) {
    QPainterPath path;
    const qreal step = kPi / points;
    qreal angle = rotationDegrees * kPi / 180.0;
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

QColor ballColor(Color color) {
    switch (color) {
        case Color::Red:
            return QColor(0xE8, 0x40, 0x3A);
        case Color::Green:
            return QColor(0x33, 0xC1, 0x5E);
        case Color::Blue:
            return QColor(0x2E, 0x7D, 0xE8);
        case Color::Yellow:
            return QColor(0xF4, 0xC5, 0x2A);
        case Color::Purple:
            return QColor(0x9C, 0x5B, 0xE8);
        case Color::Orange:
            return QColor(0xFF, 0x8A, 0x2B);
        case Color::Cyan:
            return QColor(0x24, 0xC7, 0xD9);
        case Color::Magenta:
            return QColor(0xE8, 0x5B, 0xB5);
        case Color::None:
            break;
    }
    return QColor(0x88, 0x88, 0x88);
}

QColor ballShadow(Color color) {
    QColor shadow = ballColor(color);
    shadow = shadow.darker(160);
    return shadow;
}

QString colorNameZh(Color color) {
    switch (color) {
        case Color::Red:
            return QStringLiteral("红色");
        case Color::Green:
            return QStringLiteral("绿色");
        case Color::Blue:
            return QStringLiteral("蓝色");
        case Color::Yellow:
            return QStringLiteral("黄色");
        case Color::Purple:
            return QStringLiteral("紫色");
        case Color::Orange:
            return QStringLiteral("橙色");
        case Color::Cyan:
            return QStringLiteral("青色");
        case Color::Magenta:
            return QStringLiteral("粉红");
        case Color::None:
            break;
    }
    return QStringLiteral("无");
}

QString colorHex(Color color) { return ballColor(color).name(); }

QString money(qint64 amount) { return QStringLiteral("¥%1").arg(amount); }

QString levelTitle(int level) {
    switch (level) {
        case 1:
            return QStringLiteral("玻璃橱窗");
        case 2:
            return QStringLiteral("后巷工作台");
        case 3:
            return QStringLiteral("节庆橱窗");
        default:
            break;
    }
    return QStringLiteral("烟花铺");
}

QString shapeName(FireworkShape shape) {
    switch (shape) {
        case FireworkShape::Default:
            return QStringLiteral("默认");
        case FireworkShape::Circle:
            return QStringLiteral("圆形");
        case FireworkShape::Star:
            return QStringLiteral("星形");
        case FireworkShape::Sakura: return "樱花";
        case FireworkShape::Letter: return "花笺";
        case FireworkShape::Text:
            return QStringLiteral("文字");
    }
    return QStringLiteral("圆形");
}

QString challengeTimingName(int elapsedSeconds, int limitSeconds) {
    if (limitSeconds <= 0) {
        return QStringLiteral("未选限时");
    }
    if (elapsedSeconds > limitSeconds) {
        return QStringLiteral("已超时");
    }
    return QStringLiteral("用时 %1 / %2 秒")
        .arg(elapsedSeconds)
        .arg(limitSeconds);
}

// 字体族按平台惯例排列：macOS 苹方 → Windows 雅黑 → 其它常见中文无衬线。
// Qt 按顺序命中第一个可用字体族；全部不可用时退回 setStyleHint 指定的通用族。
const QStringList cjkFamilies{
    QStringLiteral("PingFang SC"),
    QStringLiteral("Hiragino Sans GB"),
    QStringLiteral("Microsoft YaHei"),
    QStringLiteral("Noto Sans CJK SC"),
    QStringLiteral("Source Han Sans SC"),
    QStringLiteral("sans-serif"),
};

const QStringList latinFamilies{
    QStringLiteral("Avenir Next"),
    QStringLiteral("Helvetica Neue"),
    QStringLiteral("Segoe UI"),
    QStringLiteral("Arial"),
    QStringLiteral("sans-serif"),
};

QFont displayFont(int pixelSize, int weight) {
    QFont font;
    font.setFamilies(cjkFamilies);
    font.setStyleHint(QFont::SansSerif);
    font.setPixelSize(pixelSize);
    font.setWeight(static_cast<QFont::Weight>(weight));
    return font;
}

QFont bodyFont(int pixelSize, int weight) {
    QFont font;
    font.setFamilies(cjkFamilies);
    font.setStyleHint(QFont::SansSerif);
    font.setPixelSize(pixelSize);
    font.setWeight(static_cast<QFont::Weight>(weight));
    return font;
}

QFont numericFont(int pixelSize, int weight) {
    QFont font;
    font.setFamilies(latinFamilies);
    font.setStyleHint(QFont::SansSerif);
    font.setPixelSize(pixelSize);
    font.setWeight(static_cast<QFont::Weight>(weight));
    return font;
}

QString applicationStyleSheet() {
    return QStringLiteral(R"(
        QWidget {
            color: #f6e9dc;
            font-family: "PingFang SC", "Hiragino Sans GB", "Microsoft YaHei";
            font-size: 14px;
        }
        QMainWindow, QStackedWidget, QWidget#pageRoot, QWidget#deskPage,
        QWidget#sortingPage, QWidget#shopPage, QWidget#settlementPage {
            background-color: #150e0c;
        }
        QFrame#card, QFrame#panel {
            background-color: #211613;
            border: 1px solid #3d2a22;
            border-radius: 18px;
        }
        QFrame#softPanel {
            background-color: #1b120f;
            border: 1px solid #33231d;
            border-radius: 14px;
        }
        QLabel#pageTitle {
            font-size: 30px;
            font-weight: 700;
            color: #fff5e9;
        }
        QLabel#sectionTitle {
            font-size: 19px;
            font-weight: 700;
            color: #fff2e2;
        }
        QLabel#cardTitle {
            font-size: 18px;
            font-weight: 700;
            color: #fff2e2;
        }
        QLabel#muted, QLabel#caption {
            color: #b9a08d;
        }
        QLabel#caption {
            font-size: 12px;
        }
        QLabel#balance {
            color: #f3b35b;
            font-size: 22px;
            font-weight: 700;
        }
        QLabel#message {
            color: #e9d6c6;
            background-color: #2b1d18;
            border: 1px solid #4a3328;
            border-radius: 10px;
            padding: 8px 12px;
        }
        QLabel#messageError {
            color: #ffd9d3;
            background-color: #3a1c18;
            border: 1px solid #7a352c;
            border-radius: 10px;
            padding: 8px 12px;
        }
        QLabel#sortingMessage, QLabel#shopMessage, QLabel#deskMessage {
            color: #e9d6c6;
            background-color: #2b1d18;
            border: 1px solid #4a3328;
            border-radius: 10px;
            padding: 8px 12px;
            font-size: 12px;
        }
        QLabel#sortingMessage[error="true"], QLabel#shopMessage[error="true"],
        QLabel#deskMessage[error="true"] {
            color: #ffd9d3;
            background-color: #3a1c18;
            border: 1px solid #7a352c;
        }
        QLabel#sortingSaveError, QLabel#shopSaveError, QLabel#deskSaveError {
            color: #ffd9d3;
            background-color: #3a1c18;
            border: 1px solid #7a352c;
            border-radius: 10px;
            padding: 8px 12px;
            font-size: 12px;
        }
        QLabel[state="met"] {
            color: #9be7b2;
            background-color: #17301f;
            border: 1px solid #2f6b43;
            border-radius: 9px;
            padding: 2px 8px;
            font-size: 12px;
        }
        QLabel[state="conflict"] {
            color: #ffc1b8;
            background-color: #3a1c18;
            border: 1px solid #7a352c;
            border-radius: 9px;
            padding: 2px 8px;
            font-size: 12px;
        }
        QLabel[state="pending"] {
            color: #f7d49a;
            background-color: #312315;
            border: 1px solid #6b4a26;
            border-radius: 9px;
            padding: 2px 8px;
            font-size: 12px;
        }
        QLabel[badge="success"] {
            color: #9be7b2;
            background-color: #17301f;
            border: 1px solid #2f6b43;
            border-radius: 9px;
            padding: 3px 9px;
            font-size: 12px;
        }
        QLabel[badge="locked"] {
            color: #a99384;
            background-color: #261b17;
            border: 1px solid #3c2a22;
            border-radius: 9px;
            padding: 3px 9px;
            font-size: 12px;
        }
        QLabel[badge="warning"] {
            color: #ffc1b8;
            background-color: #3a1c18;
            border: 1px solid #7a352c;
            border-radius: 9px;
            padding: 3px 9px;
            font-size: 12px;
        }
        QLabel[badge="pending"] {
            color: #f7d49a;
            background-color: #312315;
            border: 1px solid #6b4a26;
            border-radius: 9px;
            padding: 3px 9px;
            font-size: 12px;
        }
        QPushButton {
            background-color: #2b1d18;
            border: 1px solid #4a3328;
            border-radius: 11px;
            padding: 9px 16px;
            font-size: 14px;
            color: #f1e2d3;
        }
        QPushButton:hover {
            background-color: #38251e;
            border-color: #6c4b39;
        }
        QLineEdit {
            background-color: #241813;
            border: 1px solid #4a3328;
            border-radius: 8px;
            padding: 4px 8px;
            color: #f6e9dc;
            selection-background-color: #f3b35b;
            selection-color: #2b1708;
        }
        QLineEdit:focus {
            border-color: #c98b4a;
        }
        QLineEdit:disabled {
            background-color: #1b120f;
            color: #b9a08d;
            border-color: #33231d;
        }
        QCheckBox {
            color: #ead8c8;
            spacing: 8px;
        }
        QCheckBox::indicator {
            width: 15px;
            height: 15px;
            border-radius: 4px;
            border: 1px solid #6c4b39;
            background-color: #241813;
        }
        QCheckBox::indicator:hover {
            border-color: #a4643d;
        }
        QCheckBox::indicator:checked {
            background-color: #f3b35b;
            border-color: #ffd08a;
        }
        QCheckBox::indicator:disabled {
            border-color: #3c2a22;
            background-color: #1b120f;
        }
        QCheckBox::indicator:checked:disabled {
            background-color: #6b4a26;
            border-color: #8d6636;
        }
        QComboBox {
            background-color: #241813;
            border: 1px solid #4a3328;
            border-radius: 7px;
            padding: 2px 8px;
            color: #f1e2d3;
        }
        QComboBox:hover {
            border-color: #6c4b39;
        }
        QComboBox QAbstractItemView {
            background-color: #241813;
            color: #f1e2d3;
            border: 1px solid #4a3328;
            selection-background-color: #f3b35b;
            selection-color: #2b1708;
        }
        QPushButton:pressed {
            background-color: #241813;
        }
        QPushButton:disabled {
            background-color: #241a16;
            color: #7b6859;
            border-color: #33241d;
        }
        QPushButton#primaryButton, QPushButton[accent="true"] {
            background-color: #f3b35b;
            border: 1px solid #ffd08a;
            color: #2b1708;
            font-weight: 700;
            padding: 11px 22px;
        }
        QPushButton#primaryButton:hover, QPushButton[accent="true"]:hover {
            background-color: #ffc676;
        }
        QPushButton#primaryButton:disabled, QPushButton[accent="true"]:disabled {
            background-color: #4a3927;
            border-color: #5a4630;
            color: #9b8467;
        }
        QPushButton#ghostButton {
            background-color: transparent;
            border: 1px solid #5a4134;
            color: #ead8c8;
        }
        QPushButton[danger="true"] {
            background-color: transparent;
            border: 1px solid #6f3c34;
            color: #e7b7ad;
        }
        QPushButton[danger="true"]:hover {
            background-color: #331b17;
        }
        QPushButton#ghostButton:hover {
            background-color: #2a1c17;
        }
        QPushButton#dangerButton {
            background-color: transparent;
            border: 1px solid #6f3c34;
            color: #e7b7ad;
        }
        QPushButton#dangerButton:hover {
            background-color: #331b17;
        }
        QScrollArea, QScrollArea > QWidget > QWidget {
            background: transparent;
            border: none;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 8px;
            margin: 0;
        }
        QScrollBar::handle:vertical {
            background: #4a3328;
            border-radius: 4px;
            min-height: 24px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
        }
        QToolTip {
            background-color: #2b1d18;
            color: #f6e9dc;
            border: 1px solid #5a4134;
            padding: 6px;
        }
    )");
}

void paintBurst(QPainter& painter, const QPointF& center, Color color, qreal radius,
                qreal alpha, bool starShape) {
    if (alpha <= 0.0) {
        return;
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    QColor base = ballColor(color);
    QColor glow = base;
    glow.setAlphaF(0.30 * alpha);
    QRadialGradient halo(center, radius * 1.15);
    halo.setColorAt(0.0, glow);
    halo.setColorAt(0.55, QColor(base.red(), base.green(), base.blue(),
                                static_cast<int>(70 * alpha)));
    halo.setColorAt(1.0, QColor(base.red(), base.green(), base.blue(), 0));
    painter.setPen(Qt::NoPen);
    painter.setBrush(halo);
    painter.drawEllipse(center, radius * 1.15, radius * 1.15);

    const int rays = 12;
    for (int i = 0; i < rays; ++i) {
        const qreal angle = (2.0 * kPi * i) / rays + 0.18;
        const qreal inner = radius * (0.22 + 0.06 * (i % 3));
        const qreal outer = radius * (i % 2 == 0 ? 1.0 : 0.78);
        const QPointF from(center.x() + std::cos(angle) * inner,
                           center.y() + std::sin(angle) * inner);
        const QPointF to(center.x() + std::cos(angle) * outer,
                         center.y() + std::sin(angle) * outer);
        QColor ray = brighten(base, 55);
        ray.setAlphaF(0.85 * alpha);
        painter.setPen(QPen(ray, 2.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(from, to);

        QColor tip = brighten(base, 110);
        tip.setAlphaF(0.95 * alpha);
        painter.setPen(Qt::NoPen);
        painter.setBrush(tip);
        if (starShape) {
            painter.drawPath(starPath(to, radius * 0.10, radius * 0.042, 5, -90));
        } else {
            painter.drawEllipse(to, radius * 0.055, radius * 0.055);
        }
    }

    QColor core = brighten(base, 120);
    core.setAlphaF(0.95 * alpha);
    painter.setPen(Qt::NoPen);
    painter.setBrush(core);
    if (starShape) {
        painter.drawPath(starPath(center, radius * 0.36, radius * 0.15, 5, -90));
    } else {
        painter.drawEllipse(center, radius * 0.16, radius * 0.16);
    }

    painter.restore();
}

void paintLampSign(QPainter& painter, const QRectF& rect, bool compact) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal scale = compact ? 0.72 : 1.0;
    const QRectF sign = rect.adjusted(8, 8, -8, -8);

    QLinearGradient board(sign.topLeft(), sign.bottomLeft());
    board.setColorAt(0.0, QColor(0x3A, 0x23, 0x15));
    board.setColorAt(1.0, QColor(0x24, 0x16, 0x10));
    painter.setPen(QPen(QColor(0xF3, 0xB3, 0x5B, 190), 2.0));
    painter.setBrush(board);
    painter.drawRoundedRect(sign, 12 * scale, 12 * scale);

    QColor glow(0xF3, 0xB3, 0x5B, 36);
    for (int i = 3; i >= 1; --i) {
        painter.setPen(QPen(QColor(glow.red(), glow.green(), glow.blue(),
                                   static_cast<int>(18 * i)),
                            i * 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(sign.adjusted(-i, -i, i, i), 12 * scale + i,
                                12 * scale + i);
    }

    // Warm bulbs along the top and bottom rails.
    painter.setPen(Qt::NoPen);
    const int bulbs = 7;
    for (int i = 0; i < bulbs; ++i) {
        const qreal x = sign.left() + sign.width() * (i + 0.75) / (bulbs + 0.5);
        QColor bulb = (i % 2 == 0) ? QColor(0xFF, 0xD9, 0x8E) : QColor(0xFF, 0x9E, 0x5A);
        bulb.setAlphaF(0.95);
        painter.setBrush(bulb);
        painter.drawEllipse(QPointF(x, sign.top() + 5 * scale), 2.6 * scale,
                            2.6 * scale);
        painter.drawEllipse(QPointF(x, sign.bottom() - 5 * scale), 2.2 * scale,
                            2.2 * scale);
    }

    QFont font = displayFont(compact ? 14 : 22, QFont::Bold);
    font.setLetterSpacing(QFont::AbsoluteSpacing, compact ? 1.5 : 3.0);
    painter.setFont(font);
    painter.setPen(QColor(0xFF, 0xDF, 0xA8));
    painter.drawText(sign, Qt::AlignCenter, QStringLiteral("烟 花 铺"));

    if (!compact) {
        QFont sub = bodyFont(9, QFont::DemiBold);
        sub.setLetterSpacing(QFont::AbsoluteSpacing, 2.6);
        painter.setFont(sub);
        painter.setPen(QColor(0xE8, 0xB4, 0x72, 190));
        painter.drawText(sign.adjusted(0, sign.height() * 0.42, 0, 0),
                         Qt::AlignHCenter | Qt::AlignTop,
                         QStringLiteral("FIREWORKS"));
    }
    painter.restore();
}

}  // namespace ui
