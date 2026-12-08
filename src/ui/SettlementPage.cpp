#include "ui/SettlementPage.h"

#include "ui/FireworksWidget.h"
#include "ui/Theme.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

namespace ui {
namespace {

QLabel* makeLabel(const QString& text, const char* objectName = nullptr) {
    auto* label = new QLabel(text);
    if (objectName != nullptr) {
        label->setObjectName(QString::fromLatin1(objectName));
    }
    return label;
}

void clearLayout(QLayout* layout) {
    while (QLayoutItem* item = layout->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }
}

QLabel* makeOrderChip(Color color, int sequence, bool big = false) {
    auto* chip = new QLabel(QStringLiteral("%1  %2").arg(sequence).arg(colorNameZh(color)));
    chip->setObjectName(QStringLiteral("settlementChip%1").arg(sequence));
    chip->setAlignment(Qt::AlignCenter);
    chip->setStyleSheet(
        QStringLiteral("color:#150e0c; background-color:%1; border-radius:10px; "
                       "padding:5px 10px; font-weight:700; font-size:%2px;")
            .arg(colorHex(color))
            .arg(big ? 14 : 12));
    return chip;
}

}  // namespace

SettlementPage::SettlementPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("settlementPage"));
    buildUi();
}

void SettlementPage::buildUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(32, 24, 32, 26);
    root->setSpacing(14);

    auto* header = new QVBoxLayout();
    header->setSpacing(4);
    auto* eyebrow = makeLabel(QStringLiteral("ORDER DELIVERED  ·  SHOW TIME"), "caption");
    eyebrow->setStyleSheet(QStringLiteral("color:#d99a55; letter-spacing:2px;"));
    header->addWidget(eyebrow);
    auto* title = makeLabel(QStringLiteral("交货成功，烟花升空"), "settlementTitle");
    title->setObjectName(QStringLiteral("settlementTitle"));
    title->setStyleSheet(
        QStringLiteral("font-size:30px; font-weight:700; color:#fff5e9;"));
    header->addWidget(title);
    subtitle_ = makeLabel(QStringLiteral("烟花按本局成品顺序燃放，收入已经记到账上。"), "muted");
    header->addWidget(subtitle_);
    root->addLayout(header);

    auto* body = new QHBoxLayout();
    body->setSpacing(16);

    auto* showCard = new QFrame();
    showCard->setObjectName(QStringLiteral("card"));
    auto* showLayout = new QVBoxLayout(showCard);
    showLayout->setContentsMargins(12, 12, 12, 10);
    showLayout->setSpacing(6);
    fireworks_ = new FireworksWidget();
    fireworks_->setObjectName(QStringLiteral("fireworkCanvas"));
    showLayout->addWidget(fireworks_, 1);
    auto* burstRow = new QHBoxLayout();
    burstLabel_ = makeLabel(QStringLiteral("准备点火"), "settlementBurstLabel");
    burstLabel_->setStyleSheet(
        QStringLiteral("color:#f3d7b2; font-size:13px; font-weight:600;"));
    burstRow->addWidget(burstLabel_);
    burstRow->addStretch(1);
    lookLabel_ = makeLabel(QString(), "lookLabel");
    lookLabel_->setStyleSheet(QStringLiteral("color:#b9a08d; font-size:12px;"));
    burstRow->addWidget(lookLabel_);
    showLayout->addLayout(burstRow);
    body->addWidget(showCard, 1);

    auto* summary = new QFrame();
    summary->setObjectName(QStringLiteral("card"));
    summary->setFixedWidth(360);
    auto* summaryLayout = new QVBoxLayout(summary);
    summaryLayout->setContentsMargins(22, 20, 22, 20);
    summaryLayout->setSpacing(10);

    summaryLayout->addWidget(makeLabel(QStringLiteral("本单结算"), "sectionTitle"));
    orderLabel_ = makeLabel(QString(), "settlementOrderLabel");
    orderLabel_->setStyleSheet(QStringLiteral("color:#cbb5a2; font-size:13px;"));
    summaryLayout->addWidget(orderLabel_);

    auto* rewardBox = new QFrame();
    rewardBox->setObjectName(QStringLiteral("softPanel"));
    auto* rewardLayout = new QVBoxLayout(rewardBox);
    rewardLayout->setContentsMargins(16, 12, 16, 12);
    rewardLayout->setSpacing(7);
    auto* baseRow = new QHBoxLayout();
    baseRow->addWidget(makeLabel(QStringLiteral("基础报酬"), "muted"));
    baseRow->addStretch(1);
    baseLabel_ = makeLabel(QStringLiteral("¥30"), "settlementBaseLabel");
    baseLabel_->setStyleSheet(QStringLiteral("color:#f0dec9; font-size:15px; font-weight:600;"));
    baseRow->addWidget(baseLabel_);
    rewardLayout->addLayout(baseRow);
    auto* tipRowWidget = new QWidget();
    auto* tipRow = new QHBoxLayout(tipRowWidget);
    tipRow->setContentsMargins(0, 0, 0, 0);
    tipRow->addWidget(makeLabel(QStringLiteral("偏好小费"), "muted"));
    tipRow->addStretch(1);
    tipLabel_ = makeLabel(QStringLiteral("+¥0"), "settlementTipLabel");
    tipLabel_->setStyleSheet(QStringLiteral("color:#9be7b2; font-size:15px; font-weight:600;"));
    tipRow->addWidget(tipLabel_);
    rewardLayout->addWidget(tipRowWidget);
    tipRowWidget_ = tipRowWidget;
    summaryLayout->addWidget(rewardBox);

    auto* balanceRow = new QHBoxLayout();
    balanceRow->addWidget(makeLabel(QStringLiteral("新余额"), "muted"));
    balanceRow->addStretch(1);
    balanceLabel_ = makeLabel(QStringLiteral("¥0"), "settlementBalanceLabel");
    balanceLabel_->setStyleSheet(
        QStringLiteral("color:#f3b35b; font-size:28px; font-weight:700;"));
    balanceRow->addWidget(balanceLabel_);
    summaryLayout->addLayout(balanceRow);

    auto* orderTitleRow = new QHBoxLayout();
    orderTitleRow->addWidget(makeLabel(QStringLiteral("燃放顺序"), "sectionTitle"));
    orderTitleRow->addStretch(1);
    completionSummary_ = makeLabel(QStringLiteral("红 → 蓝"), "settlementOrderSummary");
    completionSummary_->setStyleSheet(QStringLiteral("color:#b9a08d; font-size:12px;"));
    orderTitleRow->addWidget(completionSummary_);
    summaryLayout->addLayout(orderTitleRow);

    chipContainer_ = new QWidget();
    chipContainer_->setObjectName(QStringLiteral("settlementChips"));
    chipLayout_ = new QHBoxLayout(chipContainer_);
    chipLayout_->setContentsMargins(0, 0, 0, 0);
    chipLayout_->setSpacing(6);
    summaryLayout->addWidget(chipContainer_);

    summaryLayout->addStretch(1);

    auto* buttons = new QVBoxLayout();
    buttons->setSpacing(8);
    auto* shopButton = new QPushButton(QStringLiteral("去外观商店"));
    shopButton->setObjectName(QStringLiteral("settlementShopButton"));
    shopButton->setProperty("accent", true);
    shopButton->setMinimumHeight(48);
    shopButton->setCursor(Qt::PointingHandCursor);
    connect(shopButton, &QPushButton::clicked, this, &SettlementPage::shopRequested);
    buttons->addWidget(shopButton);
    auto* deskButton = new QPushButton(QStringLiteral("回订单台，接下一单"));
    deskButton->setObjectName(QStringLiteral("settlementDeskButton"));
    deskButton->setMinimumHeight(44);
    deskButton->setCursor(Qt::PointingHandCursor);
    connect(deskButton, &QPushButton::clicked, this, &SettlementPage::deskRequested);
    buttons->addWidget(deskButton);
    summaryLayout->addLayout(buttons);

    body->addWidget(summary);
    root->addLayout(body, 1);

    connect(fireworks_, &FireworksWidget::burstStarted, this,
            &SettlementPage::onBurstStarted);
    connect(fireworks_, &FireworksWidget::sequenceFinished, this, [this]() {
        burstLabel_->setText(QStringLiteral("演出结束 · 收入已入账"));
    });
}

void SettlementPage::showResult(const DeliveryResult& result, int newBalance,
                                const std::vector<Color>& order, bool starShape,
                                bool preferenceOrder, const QString& orderLabel) {
    order_ = order;
    fireworks_->stop();
    baseLabel_->setText(money(result.baseReward));
    if (!preferenceOrder) {
        tipLabel_->setText(money(0));
        tipLabel_->setStyleSheet(
            QStringLiteral("color:#b9a08d; font-size:15px; font-weight:600;"));
    } else if (result.tip > 0) {
        tipLabel_->setText(QStringLiteral("+%1").arg(money(result.tip)));
        tipLabel_->setStyleSheet(
            QStringLiteral("color:#9be7b2; font-size:15px; font-weight:600;"));
    } else {
        tipLabel_->setText(QStringLiteral("未达成"));
        tipLabel_->setStyleSheet(
            QStringLiteral("color:#9b8467; font-size:15px; font-weight:600;"));
    }
    balanceLabel_->setText(money(newBalance));
    orderLabel_->setText(orderLabel + QStringLiteral(" · ")
                         + (preferenceOrder ? QStringLiteral("偏好单")
                                            : QStringLiteral("普通单")));
    lookLabel_->setText(starShape ? QStringLiteral("星形烟花 · 已生效")
                                  : QStringLiteral("默认圆形烟花"));
    completionSummary_->setText(order.empty()
                                    ? QStringLiteral("无成品")
                                    : QStringLiteral("%1 发").arg(order.size()));
    rebuildOrderChips(order);
    burstLabel_->setText(QStringLiteral("准备点火"));
    subtitle_->setText(
        QStringLiteral("烟花按本局成品顺序燃放，%1 已经记到账上。")
            .arg(money(newBalance)));

    fireworks_->playSequence(order, starShape, 1000);
}

void SettlementPage::rebuildOrderChips(const std::vector<Color>& order) {
    clearLayout(chipLayout_);
    if (order.empty()) {
        return;
    }
    for (std::size_t index = 0; index < order.size(); ++index) {
        chipLayout_->addWidget(makeOrderChip(order[index], static_cast<int>(index) + 1));
        if (index + 1 < order.size()) {
            auto* arrow = makeLabel(QStringLiteral("→"));
            arrow->setStyleSheet(QStringLiteral("color:#7f6a5b;"));
            chipLayout_->addWidget(arrow);
        }
    }
    chipLayout_->addStretch(1);
}

void SettlementPage::onBurstStarted(int index, Color color) {
    burstLabel_->setText(QStringLiteral("第 %1 / %2 发 · %3烟花")
                             .arg(index + 1)
                             .arg(order_.size())
                             .arg(colorNameZh(color)));
}

void SettlementPage::hideEvent(QHideEvent* event) {
    fireworks_->stop();
    QWidget::hideEvent(event);
}

}  // namespace ui
