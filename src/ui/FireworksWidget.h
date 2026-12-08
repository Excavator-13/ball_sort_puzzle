#pragma once

#include "core/Color.h"

#include <QElapsedTimer>
#include <QTimer>
#include <QVector>
#include <QWidget>

#include <random>
#include <vector>
#include "ui/CoreAliases.h"

namespace ui {

/// Canvas that fires one coloured burst after another.  The same component is
/// used for the shop's star preview and for the delivery show.
class FireworksWidget : public QWidget {
    Q_OBJECT

public:
    explicit FireworksWidget(QWidget* parent = nullptr);

    /// Plays one burst per colour, in the given order.  intervalMs is the gap
    /// between the starts of consecutive bursts.
    void playSequence(const std::vector<Color>& colors, bool starShape,
                      int intervalMs = 1050);
    /// Repeats a single burst (shop trial).
    void playSingle(Color color, bool starShape);
    void stop();

    bool isPlaying() const { return playing_; }
    bool starShape() const { return starShape_; }
    int currentIndex() const { return currentIndex_; }
    int burstCount() const { return static_cast<int>(sequence_.size()); }

signals:
    void burstStarted(int index, Color color);
    void sequenceFinished();

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    struct Spark {
        qreal angle = 0.0;
        qreal speed = 1.0;
        qreal size = 1.0;
        qreal twinkle = 0.0;
    };

    void tick();
    void startBurst(int index);
    QPointF burstCenter(int index) const;
    void paintSpark(QPainter& painter, const QPointF& center, qreal radius,
                    const QColor& color, qreal alpha, qreal size) const;

    std::vector<Color> sequence_;
    QVector<Spark> sparks_;
    QVector<QPointF> skyStars_;
    QTimer timer_;
    QElapsedTimer burstClock_;
    std::mt19937 rng_{20261208u};

    bool playing_ = false;
    bool starShape_ = false;
    bool looping_ = false;
    int currentIndex_ = -1;
    int intervalMs_ = 1050;
};

}  // namespace ui
