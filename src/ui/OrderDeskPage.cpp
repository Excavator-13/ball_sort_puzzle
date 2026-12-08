#include "ui/OrderDeskPage.h"

#include "core/Levels.h"
#include "ui/MiniBoardWidget.h"
#include "ui/Theme.h"

#include <QFrame>
#include <QHBoxLayout>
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

void repolish(QWidget* widget) {
    if (widget == nullptr) {
        return;
    }
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

}  // namespace

OrderDeskPage::OrderDeskPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("deskPage"));
    buildUi();
    refresh();
}

void OrderDeskPage::buildUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(36, 28, 36, 28);
    root->setSpacing(18);

    auto* header = new QHBoxLayout();
    header->setSpacing(20);

    auto* titles = new QVBoxLayout();
    titles->setSpacing(5);
    auto* eyebrow = makeLabel(QStringLiteral("FIREWORKS SHOP  ·  ORDER DESK"), "caption");
    eyebrow->setStyleSheet(QStringLiteral("color:#d99a55; letter-spacing:2px;"));
    titles->addWidget(eyebrow);
    titles->addWidget(makeLabel(QStringLiteral("分拣小店"), "pageTitle"));
    auto* subtitle = makeLabel(
        QStringLiteral("把彩球分拣成烟花，按订单交货赚取今天的收入。"), "muted");
    subtitle->setStyleSheet(QStringLiteral("font-size:15px;"));
    titles->addWidget(subtitle);
    header->addLayout(titles, 1);

    auto* balanceCard = new QFrame();
    balanceCard->setObjectName(QStringLiteral("card"));
    auto* balanceLayout = new QVBoxLayout(balanceCard);
    balanceLayout->setContentsMargins(20, 12, 20, 12);
    balanceLayout->setSpacing(2);
    auto* balanceCaption = makeLabel(QStringLiteral("当前余额"), "caption");
    balanceLayout->addWidget(balanceCaption);
    balanceLabel_ = makeLabel(QStringLiteral("¥0"), "balance");
    balanceLabel_->setObjectName(QStringLiteral("deskBalanceLabel"));
    balanceLayout->addWidget(balanceLabel_);
    header->addWidget(balanceCard, 0, Qt::AlignVCenter);

    auto* shopButton = new QPushButton(QStringLiteral("外观商店"));
    shopButton->setObjectName(QStringLiteral("shopButton"));
    shopButton->setCursor(Qt::PointingHandCursor);
    shopButton->setMinimumHeight(46);
    connect(shopButton, &QPushButton::clicked, this, &OrderDeskPage::shopRequested);
    header->addWidget(shopButton, 0, Qt::AlignVCenter);

    root->addLayout(header);

    messageLabel_ = new QLabel();
    messageLabel_->setObjectName(QStringLiteral("deskMessage"));
    messageLabel_->setWordWrap(true);
    messageLabel_->hide();
    root->addWidget(messageLabel_);

    auto* sectionRow = new QHBoxLayout();
    sectionRow->addWidget(makeLabel(QStringLiteral("今日订单"), "sectionTitle"));
    sectionRow->addStretch(1);
    sectionRow->addWidget(
        makeLabel(QStringLiteral("完成上一关交货后开放下一关 · 已开放订单可重接"), "caption"));
    root->addLayout(sectionRow);

    auto* cardsRow = new QHBoxLayout();
    cardsRow->setSpacing(16);
    const std::vector<LevelDefinition>& levels = levelDefinitions();
    for (const LevelDefinition& level : levels) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("card"));
        card->setMinimumWidth(250);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        auto* layout = new QVBoxLayout(card);
        layout->setContentsMargins(18, 16, 18, 16);
        layout->setSpacing(8);

        auto* topRow = new QHBoxLayout();
        auto* levelLabel =
            makeLabel(QStringLiteral("第 %1 关").arg(level.index), "caption");
        levelLabel->setStyleSheet(QStringLiteral("color:#d99a55; font-weight:600;"));
        topRow->addWidget(levelLabel);
        topRow->addStretch(1);
        Card entry;
        entry.status = makeLabel(QStringLiteral("未开放"));
        entry.status->setObjectName(
            QStringLiteral("levelStatus%1").arg(level.index));
        entry.status->setProperty("badge", "locked");
        topRow->addWidget(entry.status);
        layout->addLayout(topRow);

        layout->addWidget(makeLabel(levelTitle(level.index), "cardTitle"));
        auto* description = makeLabel(levelSubtitle(level.index), "muted");
        description->setWordWrap(true);
        description->setMinimumHeight(42);
        layout->addWidget(description);

        auto* preview = new MiniBoardWidget();
        const std::optional<Puzzle> puzzle = makePuzzle(level.index, OrderType::Normal);
        if (puzzle) {
            preview->setTubes(puzzle->initialTubes);
        }
        layout->addWidget(preview);
        if (puzzle) {
            int ballCount = 0;
            for (const Tube& tube : puzzle->initialTubes) {
                ballCount += static_cast<int>(tube.size());
            }
            auto* stats = makeLabel(
                QStringLiteral("盘面 %1 根管 · %2 颗彩球 · %3 种颜色")
                    .arg(puzzle->initialTubes.size())
                    .arg(ballCount)
                    .arg(puzzle->colorCount),
                "caption");
            stats->setAlignment(Qt::AlignCenter);
            layout->addWidget(stats);
        }
        layout->addStretch(1);

        auto* reward = makeLabel(
            QStringLiteral("基础报酬  %1").arg(money(level.baseReward)), "caption");
        reward->setStyleSheet(QStringLiteral("color:#e7cba9; font-size:12px;"));
        layout->addWidget(reward);
        if (level.offersPreference) {
            layout->addWidget(makeLabel(
                QStringLiteral("偏好单：红色先完成、蓝色最后完成，小费 +%1")
                    .arg(money(level.preferenceTip)),
                "caption"));
        }

        entry.normal = new QPushButton(level.index == 1 ? QStringLiteral("接下第一单")
                                                        : QStringLiteral("接普通单"));
        entry.normal->setObjectName(
            QStringLiteral("acceptLevel%1").arg(level.index));
        entry.normal->setCursor(Qt::PointingHandCursor);
        entry.normal->setMinimumHeight(40);
        if (level.index == 1) {
            entry.normal->setProperty("accent", true);
            entry.normal->setText(QStringLiteral("接下第一单"));
        }
        connect(entry.normal, &QPushButton::clicked, this, [this, level]() {
            emit acceptRequested(level.index, OrderType::Normal);
        });
        layout->addWidget(entry.normal);

        if (level.offersPreference) {
            entry.preference =
                new QPushButton(QStringLiteral("接偏好单 · 小费 +%1")
                                    .arg(money(level.preferenceTip)));
            entry.preference->setObjectName(QStringLiteral("acceptLevel3Preference"));
            entry.preference->setProperty("accent", true);
            entry.preference->setCursor(Qt::PointingHandCursor);
            entry.preference->setMinimumHeight(40);
            connect(entry.preference, &QPushButton::clicked, this, [this, level]() {
                emit acceptRequested(level.index, OrderType::Preference);
            });
            layout->addWidget(entry.preference);
        }

        entry.frame = card;
        cards_.push_back(entry);
        cardsRow->addWidget(card, 1);
    }
    root->addLayout(cardsRow, 1);

    auto* footer = makeLabel(
        QStringLiteral("提示：选中一根管后，空管或同色顶球的目标管会亮起。每次交货结算一次。"),
        "caption");
    footer->setAlignment(Qt::AlignCenter);
    root->addWidget(footer);
}

void OrderDeskPage::setProgress(const ProgressState& progress) {
    progress_ = progress;
    refresh();
}

void OrderDeskPage::setMessage(const QString& text, bool error) {
    if (text.isEmpty()) {
        messageLabel_->hide();
        return;
    }
    messageLabel_->setProperty("error", error);
    repolish(messageLabel_);
    messageLabel_->setText(text);
    messageLabel_->show();
}

void OrderDeskPage::refresh() {
    balanceLabel_->setText(money(progress_.balance));

    const std::vector<LevelDefinition>& levels = levelDefinitions();
    for (std::size_t index = 0; index < cards_.size() && index < levels.size(); ++index) {
        Card& card = cards_[index];
        const LevelDefinition& level = levels[index];
        const bool unlocked = progress_.maxUnlockedLevel >= level.index;
        const bool deliveredBefore = progress_.maxUnlockedLevel > level.index;

        card.status->setProperty("badge", unlocked ? "success" : "locked");
        repolish(card.status);
        card.status->setText(
            unlocked ? (deliveredBefore ? QStringLiteral("可重接") : QStringLiteral("已开放"))
                     : QStringLiteral("未开放"));

        card.normal->setEnabled(unlocked);
        if (card.preference != nullptr) {
            card.preference->setEnabled(unlocked);
        }

        if (!unlocked) {
            card.normal->setToolTip(QStringLiteral("完成第 %1 关交货后开放")
                                        .arg(level.index - 1));
        } else {
            card.normal->setToolTip(QString());
        }

        if (level.index == 1) {
            card.normal->setText(
                deliveredBefore ? QStringLiteral("再接第一单")
                                : (unlocked ? QStringLiteral("接下第一单")
                                            : QStringLiteral("等待开放")));
        } else {
            card.normal->setText(deliveredBefore ? QStringLiteral("再接普通单")
                                                 : QStringLiteral("接普通单"));
        }
        if (card.preference != nullptr) {
            card.preference->setText(
                deliveredBefore
                    ? QStringLiteral("再接偏好单 · 小费 +%1").arg(money(level.preferenceTip))
                    : QStringLiteral("接偏好单 · 小费 +%1").arg(money(level.preferenceTip)));
        }
    }
}

}  // namespace ui
