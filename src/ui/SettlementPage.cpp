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
        if (QLayout* child = item->layout()) {
            clearLayout(child);
            delete child;
        }
        delete item;
    }
}

QLabel* makeOrderChip(const FireworkShot& shot, int sequence) {
    auto* chip = new QLabel(
        QStringLiteral("%1 %2 · %3").arg(sequence).arg(colorNameZh(shot.color),
                                                      shapeName(shot.shape)));
    chip->setObjectName(QStringLiteral("settlementChip%1").arg(sequence));
    chip->setAlignment(Qt::AlignCenter);
    chip->setStyleSheet(
        QStringLiteral("color:#150e0c; background-color:%1; border-radius:10px; "
                       "padding:5px 9px; font-weight:700; font-size:12px;")
            .arg(colorHex(shot.color)));
    return chip;
}

QString tipText(bool selected, bool met, int tip) {
    if (!selected) {
        return QStringLiteral("未选挑战");
    }
    if (!met) {
        return QStringLiteral("未达成");
    }
    return QStringLiteral("+%1").arg(money(tip));
}

void styleTip(QLabel* label, bool selected, bool met) {
    if (!selected) {
        label->setStyleSheet(QStringLiteral("color:#b9a08d; font-size:15px; font-weight:600;"));
    } else if (met) {
        label->setStyleSheet(QStringLiteral("color:#9be7b2; font-size:15px; font-weight:600;"));
    } else {
        label->setStyleSheet(QStringLiteral("color:#9b8467; font-size:15px; font-weight:600;"));
    }
}

}  // namespace

SettlementPage::SettlementPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("settlementPage"));
    buildUi();
}

void SettlementPage::buildUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 22, 30, 24);
    root->setSpacing(12);

    auto* header = new QVBoxLayout();
    header->setSpacing(3);
    auto* eyebrow = makeLabel(QStringLiteral("ORDER DELIVERED  ·  SHOW TIME"), "caption");
    eyebrow->setStyleSheet(QStringLiteral("color:#d99a55; letter-spacing:2px;"));
    header->addWidget(eyebrow);
    auto* title = makeLabel(QStringLiteral("交货成功，烟花升空"), "settlementTitle");
    title->setStyleSheet(
        QStringLiteral("font-size:29px; font-weight:700; color:#fff5e9;"));
    header->addWidget(title);
    subtitle_ = makeLabel(QStringLiteral("烟花按本局编排燃放，收入已经记到账上。"), "muted");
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
    summary->setFixedWidth(372);
    auto* summaryLayout = new QVBoxLayout(summary);
    summaryLayout->setContentsMargins(20, 18, 20, 18);
    summaryLayout->setSpacing(9);

    summaryLayout->addWidget(makeLabel(QStringLiteral("本单结算"), "sectionTitle"));
    orderLabel_ = makeLabel(QString(), "settlementOrderLabel");
    orderLabel_->setStyleSheet(QStringLiteral("color:#cbb5a2; font-size:13px;"));
    summaryLayout->addWidget(orderLabel_);

    auto* rewardBox = new QFrame();
    rewardBox->setObjectName(QStringLiteral("softPanel"));
    auto* rewardLayout = new QVBoxLayout(rewardBox);
    rewardLayout->setContentsMargins(14, 10, 14, 10);
    rewardLayout->setSpacing(6);
    auto* baseRow = new QHBoxLayout();
    baseRow->addWidget(makeLabel(QStringLiteral("基础报酬"), "muted"));
    baseRow->addStretch(1);
    baseLabel_ = makeLabel(QStringLiteral("¥30"), "settlementBaseLabel");
    baseLabel_->setStyleSheet(QStringLiteral("color:#f0dec9; font-size:15px; font-weight:600;"));
    baseRow->addWidget(baseLabel_);
    rewardLayout->addLayout(baseRow);

    auto* timingRow = new QHBoxLayout();
    timingRow->addWidget(makeLabel(QStringLiteral("限时小费"), "muted"));
    timingRow->addStretch(1);
    timingLabel_ = makeLabel(QStringLiteral("未选挑战"), "settlementTimingLabel");
    timingRow->addWidget(timingLabel_);
    rewardLayout->addLayout(timingRow);

    auto* orderTipRow = new QHBoxLayout();
    orderTipRow->addWidget(makeLabel(QStringLiteral("顺序小费"), "muted"));
    orderTipRow->addStretch(1);
    orderTipLabel_ = makeLabel(QStringLiteral("未选挑战"), "settlementTipLabel");
    orderTipRow->addWidget(orderTipLabel_);
    rewardLayout->addLayout(orderTipRow);
    summaryLayout->addWidget(rewardBox);

    auto* balanceRow = new QHBoxLayout();
    balanceRow->addWidget(makeLabel(QStringLiteral("新余额"), "muted"));
    balanceRow->addStretch(1);
    balanceLabel_ = makeLabel(QStringLiteral("¥0"), "settlementBalanceLabel");
    balanceLabel_->setStyleSheet(
        QStringLiteral("color:#f3b35b; font-size:27px; font-weight:700;"));
    balanceRow->addWidget(balanceLabel_);
    summaryLayout->addLayout(balanceRow);

    auto* orderTitleRow = new QHBoxLayout();
    orderTitleRow->addWidget(makeLabel(QStringLiteral("燃放编排"), "sectionTitle"));
    orderTitleRow->addStretch(1);
    completionSummary_ = makeLabel(QStringLiteral("无成品"), "settlementOrderSummary");
    completionSummary_->setStyleSheet(QStringLiteral("color:#b9a08d; font-size:11px;"));
    orderTitleRow->addWidget(completionSummary_);
    summaryLayout->addLayout(orderTitleRow);

    chipContainer_ = new QWidget();
    chipContainer_->setObjectName(QStringLiteral("settlementChips"));
    chipLayout_ = new QHBoxLayout(chipContainer_);
    chipLayout_->setContentsMargins(0, 0, 0, 0);
    chipLayout_->setSpacing(5);
    summaryLayout->addWidget(chipContainer_);

    summaryLayout->addStretch(1);

    auto* buttons = new QVBoxLayout();
    buttons->setSpacing(7);
    nextButton_ = new QPushButton(QStringLiteral("接下一单"));
    nextButton_->setObjectName(QStringLiteral("settlementNextButton"));
    nextButton_->setProperty("accent", true);
    nextButton_->setMinimumHeight(46);
    nextButton_->setCursor(Qt::PointingHandCursor);
    connect(nextButton_, &QPushButton::clicked, this, &SettlementPage::nextRequested);
    buttons->addWidget(nextButton_);

    auto* shopButton = new QPushButton(QStringLiteral("去外观商店"));
    shopButton->setObjectName(QStringLiteral("settlementShopButton"));
    shopButton->setMinimumHeight(42);
    shopButton->setCursor(Qt::PointingHandCursor);
    connect(shopButton, &QPushButton::clicked, this, &SettlementPage::shopRequested);
    buttons->addWidget(shopButton);

    replayButton_ = new QPushButton(QStringLiteral("重看这场烟花"));
    replayButton_->setObjectName(QStringLiteral("settlementReplayButton"));
    replayButton_->setMinimumHeight(40);
    replayButton_->setCursor(Qt::PointingHandCursor);
    connect(replayButton_, &QPushButton::clicked, this, &SettlementPage::replay);
    buttons->addWidget(replayButton_);

    auto* deskButton = new QPushButton(QStringLiteral("历史订单"));
    deskButton->setObjectName(QStringLiteral("settlementDeskButton"));
    deskButton->setMinimumHeight(40);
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
                                const ShowArrangement& arrangement,
                                const std::vector<Color>& order,
                                const QString& orderLabel,
                                const QString& nextLabel) {
    arrangement_ = arrangement;
    order_ = order;
    fireworks_->stop();

    baseLabel_->setText(money(result.baseReward));
    timingLabel_->setText(tipText(result.timedChallenge, result.timedMet,
                                  result.timingTip));
    styleTip(timingLabel_, result.timedChallenge, result.timedMet);
    orderTipLabel_->setText(tipText(result.orderedChallenge, result.orderedMet,
                                    result.orderTip));
    styleTip(orderTipLabel_, result.orderedChallenge, result.orderedMet);
    balanceLabel_->setText(money(newBalance));
    orderLabel_->setText(orderLabel);

    if (!result.timedChallenge && !result.orderedChallenge) {
        lookLabel_->setText(QStringLiteral("基础报酬 · 未选挑战"));
    } else {
        lookLabel_->setText(
            QStringLiteral("小费合计 +%1").arg(money(result.tip())));
    }

    completionSummary_->setText(order.empty()
                                    ? QStringLiteral("无成品")
                                    : QStringLiteral("%1 发").arg(order.size()));
    rebuildOrderChips(order, arrangement);
    burstLabel_->setText(QStringLiteral("准备点火"));
    subtitle_->setText(
        QStringLiteral("烟花按本局成品顺序燃放，%1 已经记到账上。")
            .arg(money(newBalance)));

    nextButton_->setText(nextLabel);
    nextButton_->setEnabled(!nextLabel.isEmpty());
    nextButton_->setVisible(!nextLabel.isEmpty());

    fireworks_->playArrangement(arrangement_, 1000);
}

void SettlementPage::replay() {
    if (arrangement_.shots.empty()) {
        return;
    }
    burstLabel_->setText(QStringLiteral("重看演出 · 不会再次结算"));
    fireworks_->playArrangement(arrangement_, 1000);
}

void SettlementPage::rebuildOrderChips(const std::vector<Color>& order,
                                       const ShowArrangement& arrangement) {
    clearLayout(chipLayout_);
    if (order.empty()) {
        return;
    }
    for (std::size_t index = 0; index < order.size(); ++index) {
        FireworkShot shot;
        shot.color = order[index];
        if (index < arrangement.shots.size()) {
            shot.shape = arrangement.shots[index].shape;
            shot.text = arrangement.shots[index].text;
        }
        chipLayout_->addWidget(makeOrderChip(shot, static_cast<int>(index) + 1));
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
