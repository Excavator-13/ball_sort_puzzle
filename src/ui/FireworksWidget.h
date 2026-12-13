#pragma once

#include "core/Board.h"
#include "ui/FireworksPainter.h"

#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>

#include <vector>

namespace ui {

/// Canvas that fires a planned show one burst after another.  Used by the
/// settlement screen, the shop's static previews and the free trials.
class FireworksWidget : public QWidget {
    Q_OBJECT

public:
    static constexpr int kShotRiseMs = 190;
    static constexpr int kShotDurationMs = 1450;

    explicit FireworksWidget(QWidget* parent = nullptr);

    void playArrangement(const ShowArrangement& arrangement, int intervalMs = 1050);
    void playSequence(const std::vector<fireworks::Color>& colors, bool starShape,
                      int intervalMs = 1050);
    void playSingle(fireworks::Color color, fireworks::FireworkShape shape,
                    const QString& text = QString(), bool lakeside = false);
    /// Paints the arrangement at its full expansion; no timer runs.
    void showStatic(const ShowArrangement& arrangement);
    void stop();

    bool isPlaying() const { return playing_; }
    bool isStatic() const { return static_; }
    int currentIndex() const { return currentIndex_; }
    int burstCount() const { return static_cast<int>(arrangement_.shots.size()); }
    const ShowArrangement& arrangement() const { return arrangement_; }
    bool lakeside() const { return arrangement_.lakeside; }
    /// Static shop previews use a larger fraction so the shape reads well in a
    /// short card.  The settlement keeps the default 0.24.
    void setRadiusFraction(qreal fraction);

    /// Pixel geometry of one planned shot for the current canvas.  Exposed so
    /// the UI test can verify the safe-area bounds.
    BurstGeometry geometryAt(int index) const;

signals:
    void burstStarted(int index, fireworks::Color color);
    void sequenceFinished();

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    struct Cache {
        bool built = false;
        QSizeF canvas;
        BurstTargets targets;
    };

    void tick();
    void clearCaches();
    const BurstTargets& targetsFor(int index, const BurstGeometry& geometry);

    ShowArrangement arrangement_;
    QTimer timer_;
    QElapsedTimer clock_;
    std::vector<Cache> caches_;

    bool playing_ = false;
    bool static_ = false;
    bool finished_ = false;
    bool looping_ = false;
    int intervalMs_ = 1050;
    int currentIndex_ = -1;
    int nextBurst_ = 0;
    qreal radiusFraction_ = 0.24;
};

}  // namespace ui
