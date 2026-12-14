#include "ui/OrderDeskPage.h"

#include "core/Levels.h"
#include "ui/MiniBoardWidget.h"
#include "ui/Theme.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

#include <algorithm>

namespace ui {
namespace {

constexpr int kHistoryPageSize = 6;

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

int historyDisplayLevelCount(const ProgressState& progress) {
    const long long unlocked = std::clamp<long long>(
        progress.maxUnlockedLevel, 1, kMaxLevel);
    // Keep the three tutorial cards visible even before they are unlocked;
    // generated cards are only created once their number is open.
    return static_cast<int>(
        std::max<long long>(kFixedLevelCount, unlocked));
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

    backButton_ = new QPushButton();
    backButton_->setObjectName(QStringLiteral("deskBackButton"));
    backButton_->setCursor(Qt::PointingHandCursor);
    setBackToSettlement(false);
    connect(backButton_, &QPushButton::clicked, this, &OrderDeskPage::backRequested);
    header->addWidget(backButton_, 0, Qt::AlignVCenter);

    header->addWidget(makeLabel(QStringLiteral("历史订单"), "pageTitle"), 1);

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

    runLabel_ = makeLabel(QString(), "deskRunLabel");
    runLabel_->setStyleSheet(QStringLiteral("color:#cbb5a2; font-size:12px;"));
    root->addWidget(runLabel_);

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

    auto* pageRow = new QHBoxLayout();
    pageRow->setSpacing(8);
    prevButton_ = new QPushButton(QStringLiteral("上一页"));
    prevButton_->setObjectName(QStringLiteral("historyPrevButton"));
    prevButton_->setCursor(Qt::PointingHandCursor);
    connect(prevButton_, &QPushButton::clicked, this, [this]() {
        if (page_ > 0) {
            --page_;
            refresh();
        }
    });
    pageRow->addWidget(prevButton_);
    pageLabel_ = makeLabel(QStringLiteral("第 1 / 1 页"), "historyPageLabel");
    pageLabel_->setAlignment(Qt::AlignCenter);
    pageLabel_->setMinimumWidth(110);
    pageRow->addWidget(pageLabel_);
    nextButton_ = new QPushButton(QStringLiteral("下一页"));
    nextButton_->setObjectName(QStringLiteral("historyNextButton"));
    nextButton_->setCursor(Qt::PointingHandCursor);
    connect(nextButton_, &QPushButton::clicked, this, [this]() {
        if (page_ + 1 < pageCount()) {
            ++page_;
            refresh();
        }
    });
    pageRow->addWidget(nextButton_);
    pageRow->addStretch(1);
    pageRow->addWidget(makeLabel(QStringLiteral("按编号跳转"), "caption"));
    jumpEdit_ = new QLineEdit();
    jumpEdit_->setObjectName(QStringLiteral("historyJumpEdit"));
    jumpEdit_->setPlaceholderText(QStringLiteral("关卡编号"));
    jumpEdit_->setMaximumWidth(110);
    connect(jumpEdit_, &QLineEdit::returnPressed, this, &OrderDeskPage::jumpToLevel);
    pageRow->addWidget(jumpEdit_);
    jumpButton_ = new QPushButton(QStringLiteral("跳转"));
    jumpButton_->setObjectName(QStringLiteral("historyJumpButton"));
    jumpButton_->setCursor(Qt::PointingHandCursor);
    connect(jumpButton_, &QPushButton::clicked, this, &OrderDeskPage::jumpToLevel);
    pageRow->addWidget(jumpButton_);
    root->addLayout(pageRow);

    auto* scroll = new QScrollArea();
    scroll->setObjectName(QStringLiteral("historyScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(
        QStringLiteral("QScrollArea { background: transparent; border: none; } "
                       "QScrollArea > QWidget > QWidget { background: transparent; }"));
    cardsContainer_ = new QWidget();
    cardsLayout_ = new QGridLayout(cardsContainer_);
    cardsLayout_->setContentsMargins(0, 0, 0, 0);
    cardsLayout_->setHorizontalSpacing(14);
    cardsLayout_->setVerticalSpacing(14);

    for (int slot = 0; slot < kHistoryPageSize; ++slot) {
        Card entry;
        entry.frame = new QFrame();
        entry.frame->setObjectName(QStringLiteral("card"));
        entry.frame->setMinimumWidth(230);
        entry.frame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        auto* layout = new QVBoxLayout(entry.frame);
        layout->setContentsMargins(16, 14, 16, 14);
        layout->setSpacing(7);

        auto* topRow = new QHBoxLayout();
        entry.levelLabel = makeLabel(QStringLiteral("第 - 关"), "caption");
        entry.levelLabel->setStyleSheet(
            QStringLiteral("color:#d99a55; font-weight:600;"));
        topRow->addWidget(entry.levelLabel);
        topRow->addStretch(1);
        entry.status = makeLabel(QStringLiteral("未开放"));
        entry.status->setProperty("badge", "locked");
        topRow->addWidget(entry.status);
        layout->addLayout(topRow);

        entry.title = makeLabel(QString(), "cardTitle");
        layout->addWidget(entry.title);
        entry.preview = new MiniBoardWidget();
        layout->addWidget(entry.preview);
        layout->addStretch(1);

        entry.reward = makeLabel(QString(), "caption");
        entry.reward->setStyleSheet(
            QStringLiteral("color:#e7cba9; font-size:11px;"));
        layout->addWidget(entry.reward);
        entry.orderHint = makeLabel(QString(), "caption");
        entry.orderHint->setWordWrap(true);
        layout->addWidget(entry.orderHint);

        entry.accept = new QPushButton();
        entry.accept->setCursor(Qt::PointingHandCursor);
        entry.accept->setMinimumHeight(38);
        connect(entry.accept, &QPushButton::clicked, this, [this, slot]() {
            if (slot < static_cast<int>(cards_.size()) &&
                cards_[static_cast<std::size_t>(slot)].level > 0) {
                emit acceptRequested(
                    cards_[static_cast<std::size_t>(slot)].level);
            }
        });
        layout->addWidget(entry.accept);
        cards_.push_back(entry);
        cardsLayout_->addWidget(entry.frame, slot / 3, slot % 3);
    }
    for (int column = 0; column < 3; ++column) {
        cardsLayout_->setColumnStretch(column, 1);
    }
    scroll->setWidget(cardsContainer_);
    root->addWidget(scroll, 1);

    refresh();
}

void OrderDeskPage::setProgress(const ProgressState& progress) {
    progress_ = progress;
    refresh();
}

void OrderDeskPage::setCurrentRun(int level, bool solved) {
    runLevel_ = level;
    runSolved_ = solved;
    refresh();
}

void OrderDeskPage::setFocusLevel(int level) {
    if (level < 1) {
        return;
    }
    const long long page = (static_cast<long long>(level) - 1) /
                           kHistoryPageSize;
    page_ = static_cast<int>(
        std::min<long long>(page, std::max(0, pageCount() - 1)));
    refresh();
}

void OrderDeskPage::setBackToSettlement(bool backToSettlement) {
    backButton_->setText(backToSettlement ? QStringLiteral("←  回结算")
                                          : QStringLiteral("←  回工作台"));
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
        QStringLiteral("切换到「%1」并放弃当前进度？")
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

int OrderDeskPage::pageCount() const {
    const int total = historyDisplayLevelCount(progress_);
    return (total - 1) / kHistoryPageSize + 1;
}

void OrderDeskPage::jumpToLevel() {
    const QString text = jumpEdit_->text().trimmed();
    bool digitsOnly = !text.isEmpty();
    for (const QChar character : text) {
        if (!character.isDigit()) {
            digitsOnly = false;
            break;
        }
    }
    bool ok = false;
    const long long level = digitsOnly ? text.toLongLong(&ok) : 0;
    if (!digitsOnly || !ok || level < 1) {
        setMessage(QStringLiteral("无效的关卡编号，请输入数字。"), true);
        return;
    }
    if (level > kMaxLevel) {
        setMessage(QStringLiteral("第 %1 关不存在。").arg(level), true);
        return;
    }
    if (level > progress_.maxUnlockedLevel) {
        setMessage(QStringLiteral("第 %1 关尚未开放。").arg(level), true);
        return;
    }
    page_ = static_cast<int>((level - 1) / kHistoryPageSize);
    jumpEdit_->clear();
    setMessage(QString());
    refresh();
}

void OrderDeskPage::refresh() {
    balanceLabel_->setText(money(progress_.balance));

    runLabel_->setVisible(runLevel_ > 0);
    if (runLevel_ > 0) {
        runLabel_->setText(
            QStringLiteral("当前：第 %1 关 · %2%3")
                .arg(runLevel_)
                .arg(levelTitle(runLevel_))
                .arg(runSolved_ ? QStringLiteral(" · 待交货") : QStringLiteral(" · 制作中")));
    }

    const int pages = pageCount();
    page_ = std::clamp(page_, 0, pages - 1);
    pageLabel_->setText(
        QStringLiteral("第 %1 / %2 页").arg(page_ + 1).arg(pages));
    prevButton_->setEnabled(page_ > 0);
    nextButton_->setEnabled(page_ + 1 < pages);

    const int totalDisplay = historyDisplayLevelCount(progress_);
    const int first = page_ * kHistoryPageSize;
    for (std::size_t slot = 0; slot < cards_.size(); ++slot) {
        Card& card = cards_[slot];
        const int offset = static_cast<int>(slot);
        if (offset >= totalDisplay - first) {
            card.level = 0;
            card.frame->hide();
            card.accept->setObjectName(
                QStringLiteral("acceptLevelEmpty%1").arg(slot));
            card.status->setObjectName(
                QStringLiteral("levelStatusEmpty%1").arg(slot));
            continue;
        }

        const int level = first + offset + 1;
        card.frame->show();
        card.level = level;
        card.levelLabel->setText(QStringLiteral("第 %1 关").arg(level));
        card.status->setObjectName(QStringLiteral("levelStatus%1").arg(level));
        card.accept->setObjectName(QStringLiteral("acceptLevel%1").arg(level));
        card.accept->setProperty("accent", level == 1);

        const bool unlocked = progress_.maxUnlockedLevel >= level;
        const bool deliveredBefore = progress_.maxUnlockedLevel > level;
        card.status->setProperty("badge", unlocked ? "success" : "locked");
        repolish(card.status);
        card.status->setText(
            unlocked ? (deliveredBefore ? QStringLiteral("已通关 · 可重玩")
                                         : QStringLiteral("已开放"))
                     : QStringLiteral("未开放"));

        card.title->setText(levelTitle(level));
        const std::optional<Puzzle> puzzle =
            makePuzzle(level, OrderType::Normal);
        if (puzzle) {
            card.preview->setTubes(puzzle->initialTubes);
            card.reward->setText(
                QStringLiteral("基础报酬 %1 · %2 色")
                    .arg(money(puzzle->baseReward))
                    .arg(puzzle->colorCount));
            card.orderHint->setVisible(puzzle->offersOrderChallenge);
            if (puzzle->offersOrderChallenge) {
                card.orderHint->setText(
                    QStringLiteral("可选顺序挑战 · %1第一、%2最后")
                        .arg(colorNameZh(puzzle->orderFirstColor),
                             colorNameZh(puzzle->orderLastColor)));
            }
        }

        card.accept->setEnabled(unlocked);
        card.accept->setToolTip(
            unlocked ? QString()
                     : QStringLiteral("完成第 %1 关交货后开放").arg(level - 1));
        card.accept->setText(level == runLevel_ ? QStringLiteral("继续本关")
                             : deliveredBefore ? QStringLiteral("重玩本关")
                                               : QStringLiteral("接单"));
        repolish(card.accept);
    }
}

}  // namespace ui
