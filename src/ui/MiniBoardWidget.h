#pragma once

#include "core/Board.h"

#include <QWidget>

#include <vector>
#include "ui/CoreAliases.h"

namespace ui {

/// Small, non-interactive board preview used on order cards.
class MiniBoardWidget : public QWidget {
    Q_OBJECT

public:
    explicit MiniBoardWidget(QWidget* parent = nullptr);

    void setTubes(const std::vector<Tube>& tubes);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::vector<Tube> tubes_;
};

}  // namespace ui
