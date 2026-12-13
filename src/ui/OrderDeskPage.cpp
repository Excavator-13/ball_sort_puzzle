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
    root->setContentsMargins(30, 20, 30, 22);
    root->setSpacing(12);

    auto* header = new QHBoxLayout();
    header->setSpacing(14);

    auto* back = new QPushButton(QStringLiteral("←  回工作台"));
    back->setObjectName(QStringLiteral("deskBackButton"));
    back->setCursor(Qt::PointingHandCursor);
    connect(back, &QPushButton::clicked, this, &OrderDeskPage::backRequested);
    header->addWidget(back, 0, Qt::AlignVCenter);

    auto* titles = new QVBoxLayout();
    titles->setSpacing(2);
    auto* eyebrow = makeLabel(QStringLiteral("FIREWORKS SHOP  ·  ORDER HISTORY"), "caption");
    eyebrow->setStyleSheet(QStringLiteral("color:#d99a55; letter-spacing:2px;"));
    titles->addWidget(eyebrow);
    titles->addWidget(makeLabel(QStringLiteral("历史订单"), "pageTitle"));
    auto* subtitle = makeLabel(
        QStringLiteral("三关固定盘面：重接已开放订单，或继续当前未交货的一单。"), "muted");
    subtitle->setStyleSheet(QStringLiteral("font-size:13px;"));
    titles->addWidget(subtitle);
    header->addLayout(titles, 1);

    auto* balanceCard = new QFrame();
    balanceCard->setObjectName(QStringLiteral("card"));
    auto* balanceLayout = new QVBoxLayout(balanceCard);
    balanceLayout->setContentsMargins(18, 8, 18, 8);
    balanceLayout->setSpacing(0);
    balanceLayout->addWidget(makeLabel(QStringLiteral("当前余额"), "caption"));
    balanceLabel_ = makeLabel(QStringLiteral("¥0"), "deskBalanceLabel");
    balanceLayout->addWidget(balanceLabel_);
    header->addWidget(balanceCard, 0, Qt::AlignVCenter);

    auto* shopButton = new QPushButton(QStringLiteral("外观商店"));
    shopButton->setObjectName(QStringLiteral("shopButton"));
    shopButton->setCursor(Qt::PointingHandCursor);
    shopButton->setMinimumHeight(42);
    connect(shopButton, &QPushButton::clicked, this, &OrderDeskPage::shopRequested);
    header->addWidget(shopButton, 0, Qt::AlignVCenter);
    root->addLayout(header);

    auto* runRow = new QHBoxLayout();
    runRow->setSpacing(10);
    runLabel_ = makeLabel(QString(), "deskRunLabel");
    runLabel_->setStyleSheet(QStringLiteral("color:#cbb5a2; font-size:12px;"));
    runRow->addWidget(runLabel_, 1);
    resumeButton_ = new QPushButton(QStringLiteral("继续当前订单"));
    resumeButton_->setObjectName(QStringLiteral("resumeButton"));
    resumeButton_->setProperty("accent", true);
    resumeButton_->setCursor(Qt::PointingHandCursor);
    resumeButton_->setMinimumHeight(36);
    connect(resumeButton_, &QPushButton::clicked, this, &OrderDeskPage::resumeRequested);
    runRow->addWidget(resumeButton_, 0, Qt::AlignVCenter);
    root->addLayout(runRow);

    messageLabel_ = new QLabel();
    messageLabel_->setObjectName(QStringLiteral("deskMessage"));
    messageLabel_->setWordWrap(true);
    messageLabel_->hide();
    root->addWidget(messageLabel_);

    switchPrompt_ = new QFrame();
    switchPrompt_->setObjectName(QStringLiteral("switchPrompt"));
    switchPrompt_->setStyleSheet(
        QStringLiteral("QFrame#switchPrompt { background:#2b1815; "
                       "border:1px solid #7a352c; border-radius:10px; }"));
    auto* promptLayout = new QHBoxLayout(switchPrompt_);
    promptLayout->setContentsMargins(12, 8, 12, 8);
    promptLayout->setSpacing(8);
    switchLabel_ = makeLabel(QString(), "switchPromptLabel");
    switchLabel_->setWordWrap(true);
    switchLabel_->setStyleSheet(QStringLiteral("color:#f0cfc7; font-size:12px;"));
    promptLayout->addWidget(switchLabel_, 1);
    switchConfirmButton_ = new QPushButton(QStringLiteral("确认切换"));
    switchConfirmButton_->setObjectName(QStringLiteral("confirmSwitchButton"));
    switchConfirmButton_->setProperty("danger", true);
    switchConfirmButton_->setCursor(Qt::PointingHandCursor);
    connect(switchConfirmButton_, &QPushButton::clicked, this,
            &OrderDeskPage::switchConfirmed);
    promptLayout->addWidget(switchConfirmButton_);
    switchCancelButton_ = new QPushButton(QStringLiteral("取消"));
    switchCancelButton_->setObjectName(QStringLiteral("cancelSwitchButton"));
    switchCancelButton_->setCursor(Qt::PointingHandCursor);
    connect(switchCancelButton_, &QPushButton::clicked, this,
            &OrderDeskPage::switchCancelled);
    promptLayout->addWidget(switchCancelButton_);
    switchPrompt_->hide();
    root->addWidget(switchPrompt_);

    saveErrorLabel_ = makeLabel(QString(), "deskSaveError");
    saveErrorLabel_->setWordWrap(true);
    saveErrorLabel_->setProperty("error", true);
    saveErrorLabel_->hide();
    auto* errorRow = new QHBoxLayout();
    errorRow->setSpacing(8);
    errorRow->addWidget(saveErrorLabel_, 1);
    retryButton_ = new QPushButton(QStringLiteral("重试保存"));
    retryButton_->setObjectName(QStringLiteral("deskRetryButton"));
    retryButton_->setCursor(Qt::PointingHandCursor);
    retryButton_->hide();
    connect(retryButton_, &QPushButton::clicked, this, &OrderDeskPage::retrySaveRequested);
    errorRow->addWidget(retryButton_, 0, Qt::AlignVCenter);
    root->addLayout(errorRow);

    auto* sectionRow = new QHBoxLayout();
    sectionRow->addWidget(makeLabel(QStringLiteral("三关订单"), "sectionTitle"));
    sectionRow->addStretch(1);
    sectionRow->addWidget(
        makeLabel(QStringLiteral("完成上一关交货后开放下一关 · 已开放订单可重玩"), "caption"));
    root->addLayout(sectionRow);

    auto* cardsRow = new QHBoxLayout();
    cardsRow->setSpacing(14);
    const std::vector<LevelDefinition>& levels = levelDefinitions();
    for (const LevelDefinition& level : levels) {
        auto* card = new QFrame();
        card->setObjectName(QStringLiteral("card"));
        card->setMinimumWidth(250);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        auto* layout = new QVBoxLayout(card);
        layout->setContentsMargins(16, 14, 16, 14);
        layout->setSpacing(7);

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
        description->setMinimumHeight(36);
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
            QStringLiteral("基础报酬  %1 · 挑战小费各 +%2")
                .arg(money(level.baseReward))
                .arg(money(kChallengeTip)),
            "caption");
        reward->setStyleSheet(QStringLiteral("color:#e7cba9; font-size:11px;"));
        layout->addWidget(reward);
        if (level.offersOrderChallenge) {
            layout->addWidget(makeLabel(
                QStringLiteral("可加选顺序挑战：红色先完成、蓝色最后完成"), "caption"));
        }

        entry.normal = new QPushButton(level.index == 1
                                          ? QStringLiteral("接下第一单")
                                          : QStringLiteral("接普通单"));
        entry.normal->setObjectName(
            QStringLiteral("acceptLevel%1").arg(level.index));
        entry.normal->setCursor(Qt::PointingHandCursor);
        entry.normal->setMinimumHeight(38);
        if (level.index == 1) {
            entry.normal->setProperty("accent", true);
        }
        connect(entry.normal, &QPushButton::clicked, this, [this, level]() {
            emit acceptRequested(level.index, OrderType::Normal);
        });
        layout->addWidget(entry.normal);

        if (level.offersOrderChallenge) {
            entry.preference =
                new QPushButton(QStringLiteral("接偏好单 · 预选顺序挑战"));
            entry.preference->setObjectName(QStringLiteral("acceptLevel3Preference"));
            entry.preference->setProperty("accent", true);
            entry.preference->setCursor(Qt::PointingHandCursor);
            entry.preference->setMinimumHeight(38);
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
        QStringLiteral("提示：选中一根管后，空管或同色顶球的目标管会亮起。每次交货结算一次，重玩同酬。"),
        "caption");
    footer->setAlignment(Qt::AlignCenter);
    root->addWidget(footer);
}

void OrderDeskPage::setProgress(const ProgressState& progress) {
    progress_ = progress;
    refresh();
}

void OrderDeskPage::setCurrentRun(bool hasRun, int level, OrderType type, bool solved) {
    hasRun_ = hasRun;
    runLevel_ = level;
    runType_ = type;
    runSolved_ = solved;
    refresh();
}

void OrderDeskPage::setMessage(const QString& text, bool error) {
    if (text.isEmpty()) {
        messageLabel_->hide();
        messageLabel_->clear();
        return;
    }
    messageLabel_->setProperty("error", error);
    repolish(messageLabel_);
    messageLabel_->setText(text);
    messageLabel_->show();
}

void OrderDeskPage::showSwitchPrompt(const QString& targetLabel) {
    if (switchPrompt_ == nullptr) {
        return;
    }
    switchLabel_->setText(
        QStringLiteral("当前订单尚未交货。切换到「%1」会放弃本单进度（余额和关卡不变）。")
            .arg(targetLabel));
    switchPrompt_->show();
}

void OrderDeskPage::hideSwitchPrompt() {
    if (switchPrompt_ != nullptr) {
        switchPrompt_->hide();
    }
}

void OrderDeskPage::showSaveError(const QString& error) {
    saveErrorLabel_->setText(QStringLiteral("存档写入失败：%1").arg(error));
    saveErrorLabel_->show();
    retryButton_->show();
}

void OrderDeskPage::clearSaveError() {
    saveErrorLabel_->hide();
    saveErrorLabel_->clear();
    retryButton_->hide();
}

void OrderDeskPage::refresh() {
    balanceLabel_->setText(money(progress_.balance));

    if (hasRun_) {
        runLabel_->setText(
            QStringLiteral("当前：第 %1 关 · %2%3")
                .arg(runLevel_)
                .arg(orderTypeName(runType_))
                .arg(runSolved_ ? QStringLiteral(" · 待交货") : QStringLiteral(" · 制作中")));
        resumeButton_->setText(
            QStringLiteral("继续第 %1 关").arg(runLevel_));
        resumeButton_->show();
    } else {
        runLabel_->setText(QStringLiteral("当前没有未交货的订单。从下方选择一单开始。"));
        resumeButton_->hide();
    }

    const std::vector<LevelDefinition>& levels = levelDefinitions();
    for (std::size_t index = 0; index < cards_.size() && index < levels.size(); ++index) {
        Card& card = cards_[index];
        const LevelDefinition& level = levels[index];
        const bool unlocked = progress_.maxUnlockedLevel >= level.index;
        const bool deliveredBefore = progress_.maxUnlockedLevel > level.index ||
                                     (level.index == levelCount() &&
                                      progress_.finalLevelCompleted);

        card.status->setProperty("badge", unlocked ? "success" : "locked");
        repolish(card.status);
        card.status->setText(
            unlocked ? (deliveredBefore ? QStringLiteral("已通关 · 可重玩")
                                         : QStringLiteral("已开放"))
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
                deliveredBefore ? QStringLiteral("重玩第一单")
                                : QStringLiteral("接下第一单"));
        } else {
            card.normal->setText(deliveredBefore ? QStringLiteral("重玩普通单")
                                                 : QStringLiteral("接普通单"));
        }
        if (card.preference != nullptr) {
            card.preference->setText(
                deliveredBefore
                    ? QStringLiteral("重玩偏好单 · 预选顺序挑战")
                    : QStringLiteral("接偏好单 · 预选顺序挑战"));
        }
    }
}

}  // namespace ui
