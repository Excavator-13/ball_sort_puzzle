#include "ui/ShopPage.h"

#include "ui/FireworksWidget.h"
#include "ui/Theme.h"

#include <QFrame>
#include <QHideEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

namespace ui {
namespace {

void repolish(QWidget* widget) {
    if (widget == nullptr) {
        return;
    }
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

QLabel* makeLabel(const QString& text, const char* objectName = nullptr) {
    auto* label = new QLabel(text);
    if (objectName != nullptr) {
        label->setObjectName(QString::fromLatin1(objectName));
    }
    return label;
}

class LampPreviewWidget : public QWidget {
public:
    explicit LampPreviewWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(180);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        QLinearGradient background(0, 0, 0, height());
        background.setColorAt(0.0, QColor(0x22, 0x16, 0x12));
        background.setColorAt(1.0, QColor(0x14, 0x0C, 0x0A));
        painter.setPen(QPen(QColor(0x3D, 0x2A, 0x22), 1.0));
        painter.setBrush(background);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 14, 14);
        const qreal signWidth = std::min<qreal>(width() - 64.0, 420.0);
        const qreal signHeight = std::min<qreal>(height() - 48.0, 112.0);
        paintLampSign(painter,
                      QRectF((width() - signWidth) / 2.0,
                             (height() - signHeight) / 2.0, signWidth, signHeight),
                      false);
    }
};

}  // namespace

ShopPage::ShopPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("shopPage"));
    buildUi();
    refresh();
}

void ShopPage::buildUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(36, 24, 36, 26);
    root->setSpacing(14);

    auto* header = new QHBoxLayout();
    header->setSpacing(14);
    auto* back = new QPushButton(QStringLiteral("←  回订单台"));
    back->setObjectName(QStringLiteral("shopBackButton"));
    back->setCursor(Qt::PointingHandCursor);
    connect(back, &QPushButton::clicked, this, &ShopPage::backRequested);
    header->addWidget(back, 0, Qt::AlignVCenter);

    auto* titles = new QVBoxLayout();
    titles->setSpacing(2);
    auto* eyebrow = makeLabel(QStringLiteral("FIREWORKS SHOP  ·  BOUTIQUE"), "caption");
    eyebrow->setStyleSheet(QStringLiteral("color:#d99a55; letter-spacing:2px;"));
    titles->addWidget(eyebrow);
    auto* title = makeLabel(QStringLiteral("外观商店"), "pageTitle");
    title->setObjectName(QStringLiteral("shopTitle"));
    titles->addWidget(title);
    titles->addWidget(makeLabel(QStringLiteral("把交货收入换成下一单看得见的变化。"), "muted"));
    header->addLayout(titles, 1);

    auto* balanceBox = new QFrame();
    balanceBox->setObjectName(QStringLiteral("card"));
    auto* balanceLayout = new QVBoxLayout(balanceBox);
    balanceLayout->setContentsMargins(18, 8, 18, 8);
    balanceLayout->setSpacing(0);
    balanceLayout->addWidget(makeLabel(QStringLiteral("当前余额"), "caption"));
    balanceLabel_ = makeLabel(QStringLiteral("¥0"), "shopBalanceLabel");
    balanceLabel_->setStyleSheet(
        QStringLiteral("color:#f3b35b; font-size:22px; font-weight:700;"));
    balanceLayout->addWidget(balanceLabel_);
    header->addWidget(balanceBox, 0, Qt::AlignVCenter);
    root->addLayout(header);

    auto* messageAndRetry = new QHBoxLayout();
    messageAndRetry->setSpacing(8);
    messageLabel_ = makeLabel(QString(), "shopMessage");
    messageLabel_->setWordWrap(true);
    messageLabel_->hide();
    messageAndRetry->addWidget(messageLabel_, 1);
    retryButton_ = new QPushButton(QStringLiteral("重试保存"));
    retryButton_->setObjectName(QStringLiteral("shopRetryButton"));
    retryButton_->setCursor(Qt::PointingHandCursor);
    retryButton_->hide();
    connect(retryButton_, &QPushButton::clicked, this, &ShopPage::retrySaveRequested);
    messageAndRetry->addWidget(retryButton_, 0, Qt::AlignVCenter);
    root->addLayout(messageAndRetry);

    auto* cards = new QHBoxLayout();
    cards->setSpacing(18);

    // Workbench lamp.
    auto* lampCard = new QFrame();
    lampCard->setObjectName(QStringLiteral("card"));
    auto* lampLayout = new QVBoxLayout(lampCard);
    lampLayout->setContentsMargins(22, 20, 22, 20);
    lampLayout->setSpacing(9);
    auto* lampTop = new QHBoxLayout();
    lampTop->addWidget(makeLabel(QStringLiteral("工作台灯牌"), "cardTitle"));
    lampTop->addStretch(1);
    lampStatus_ = makeLabel(QStringLiteral("可购买"));
    lampStatus_->setObjectName(QStringLiteral("lampStatusLabel"));
    lampStatus_->setProperty("badge", "pending");
    lampTop->addWidget(lampStatus_);
    lampLayout->addLayout(lampTop);
    auto* lampDescription = makeLabel(
        QStringLiteral("接单后出现在分拣盘面上方的霓虹灯牌，与彩球和落点高亮分开绘制。"),
        "muted");
    lampDescription->setWordWrap(true);
    lampDescription->setMinimumHeight(38);
    lampLayout->addWidget(lampDescription);
    auto* lampPreview = new LampPreviewWidget();
    lampPreview->setObjectName(QStringLiteral("lampPreviewWidget"));
    lampLayout->addWidget(lampPreview, 1);
    lampLayout->addWidget(makeLabel(QStringLiteral("生效场景：后续每一单的分拣盘面"), "caption"));

    auto* lampFooter = new QHBoxLayout();
    lampPrice_ = makeLabel(QStringLiteral("¥30"), "lampPriceLabel");
    lampPrice_->setStyleSheet(
        QStringLiteral("color:#f3b35b; font-size:26px; font-weight:700;"));
    lampFooter->addWidget(lampPrice_);
    lampFooter->addStretch(1);
    buyLamp_ = new QPushButton(QStringLiteral("购买"));
    buyLamp_->setObjectName(QStringLiteral("buyLampButton"));
    buyLamp_->setProperty("accent", true);
    buyLamp_->setCursor(Qt::PointingHandCursor);
    buyLamp_->setMinimumHeight(42);
    connect(buyLamp_, &QPushButton::clicked, this,
            [this]() { emit buyRequested(QString::fromLatin1(kLampItemId)); });
    lampFooter->addWidget(buyLamp_);
    lampLayout->addLayout(lampFooter);
    cards->addWidget(lampCard, 1);

    // Star firework.
    auto* starCard = new QFrame();
    starCard->setObjectName(QStringLiteral("card"));
    auto* starLayout = new QVBoxLayout(starCard);
    starLayout->setContentsMargins(22, 20, 22, 20);
    starLayout->setSpacing(9);
    auto* starTop = new QHBoxLayout();
    starTop->addWidget(makeLabel(QStringLiteral("星形烟花"), "cardTitle"));
    starTop->addStretch(1);
    starStatus_ = makeLabel(QStringLiteral("可购买"));
    starStatus_->setObjectName(QStringLiteral("starStatusLabel"));
    starStatus_->setProperty("badge", "pending");
    starTop->addWidget(starStatus_);
    starLayout->addLayout(starTop);
    auto* starDescription = makeLabel(
        QStringLiteral("购买时试放一次；之后每次交货，成品烟花都会用星形绽放。"),
        "muted");
    starDescription->setWordWrap(true);
    starDescription->setMinimumHeight(38);
    starLayout->addWidget(starDescription);
    starPreview_ = new FireworksWidget();
    starPreview_->setObjectName(QStringLiteral("starPreviewWidget"));
    starPreview_->setMinimumHeight(180);
    starLayout->addWidget(starPreview_, 1);
    auto* previewRow = new QHBoxLayout();
    previewRow->addWidget(makeLabel(QStringLiteral("生效场景：交货燃放"), "caption"));
    previewRow->addStretch(1);
    previewStar_ = new QPushButton(QStringLiteral("试放"));
    previewStar_->setObjectName(QStringLiteral("previewStarButton"));
    previewStar_->setCursor(Qt::PointingHandCursor);
    connect(previewStar_, &QPushButton::clicked, this, &ShopPage::playStarPreview);
    previewRow->addWidget(previewStar_);
    starLayout->addLayout(previewRow);

    auto* starFooter = new QHBoxLayout();
    starPrice_ = makeLabel(QStringLiteral("¥30"), "starPriceLabel");
    starPrice_->setStyleSheet(
        QStringLiteral("color:#f3b35b; font-size:26px; font-weight:700;"));
    starFooter->addWidget(starPrice_);
    starFooter->addStretch(1);
    buyStar_ = new QPushButton(QStringLiteral("购买"));
    buyStar_->setObjectName(QStringLiteral("buyStarButton"));
    buyStar_->setProperty("accent", true);
    buyStar_->setCursor(Qt::PointingHandCursor);
    buyStar_->setMinimumHeight(42);
    connect(buyStar_, &QPushButton::clicked, this,
            [this]() { emit buyRequested(QString::fromLatin1(kStarItemId)); });
    starFooter->addWidget(buyStar_);
    starLayout->addLayout(starFooter);
    cards->addWidget(starCard, 1);

    root->addLayout(cards, 1);

    auto* footer = makeLabel(
        QStringLiteral("每件商品只能购买一次，购买成功后立即生效并保存。完成第一单的基础报酬即可买下任意一件。"),
        "caption");
    footer->setAlignment(Qt::AlignCenter);
    root->addWidget(footer);
}

QString ShopPage::insufficientText(const ShopItem& item) const {
    return QStringLiteral("还差 %1").arg(money(item.price - progress_.balance));
}

void ShopPage::setProgress(const ProgressState& progress) {
    progress_ = progress;
    refresh();
}

void ShopPage::refresh() {
    balanceLabel_->setText(money(progress_.balance));

    const ShopItem* lamp = findShopItem(kLampItemId);
    const ShopItem* star = findShopItem(kStarItemId);
    if (lamp == nullptr || star == nullptr) {
        return;
    }

    auto updateCard = [this](const ShopItem& item, bool owned, QLabel* status,
                             QLabel* price, QPushButton* buy) {
        price->setText(money(item.price));
        if (owned) {
            status->setText(QStringLiteral("已拥有 · 已生效"));
            status->setProperty("badge", "success");
            buy->setText(QStringLiteral("已购买"));
            buy->setEnabled(false);
        } else if (progress_.balance >= item.price) {
            status->setText(QStringLiteral("可购买"));
            status->setProperty("badge", "pending");
            buy->setText(QStringLiteral("购买 · %1").arg(money(item.price)));
            buy->setEnabled(true);
        } else {
            status->setText(
                QStringLiteral("余额不足 · %1").arg(insufficientText(item)));
            status->setProperty("badge", "warning");
            buy->setText(QStringLiteral("购买 · %1").arg(money(item.price)));
            buy->setEnabled(true);
        }
        repolish(status);
    };

    updateCard(*lamp, ownsLamp(progress_), lampStatus_, lampPrice_, buyLamp_);
    updateCard(*star, ownsStar(progress_), starStatus_, starPrice_, buyStar_);

    previewStar_->setEnabled(ownsStar(progress_));
    previewStar_->setText(ownsStar(progress_) ? QStringLiteral("再试放")
                                              : QStringLiteral("购买后试放"));
}

void ShopPage::setMessage(const QString& text, bool error) {
    if (text.isEmpty()) {
        messageLabel_->hide();
        return;
    }
    messageLabel_->setProperty("error", error);
    repolish(messageLabel_);
    messageLabel_->setText(text);
    messageLabel_->show();
}

void ShopPage::playStarPreview() {
    starPreview_->playSequence({Color::Yellow}, true, 900);
}

void ShopPage::showSaveError(const QString& error) {
    setMessage(
        QStringLiteral("购买未保存：%1\n余额尚未扣除，请点击“重试保存”完成购买。")
            .arg(error),
        true);
    retryButton_->show();
}

void ShopPage::clearSaveError() {
    messageLabel_->hide();
    messageLabel_->clear();
    retryButton_->hide();
}

void ShopPage::hideEvent(QHideEvent* event) {
    if (starPreview_ != nullptr) {
        starPreview_->stop();
    }
    QWidget::hideEvent(event);
}

}  // namespace ui
