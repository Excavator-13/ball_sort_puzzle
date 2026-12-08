#include "ui/SortingPage.h"

#include "core/Levels.h"
#include "ui/SortingBoardWidget.h"
#include "ui/Theme.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

#include <algorithm>

namespace ui {
namespace {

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

QLabel* makeLabel(const QString& text, const char* objectName = nullptr,
                  const char* cssClass = nullptr) {
    auto* label = new QLabel(text);
    if (objectName != nullptr) {
        label->setObjectName(QString::fromLatin1(objectName));
    }
    if (cssClass != nullptr) {
        label->setProperty("class", QString::fromLatin1(cssClass));
    }
    return label;
}

QLabel* makeChip(Color color, int sequence) {
    auto* chip = new QLabel(QString::number(sequence));
    chip->setFixedSize(34, 34);
    chip->setAlignment(Qt::AlignCenter);
    chip->setToolTip(QStringLiteral("%1 · 第 %2 发").arg(colorNameZh(color)).arg(sequence));
    chip->setAccessibleName(
        QStringLiteral("%1烟花，第%2发").arg(colorNameZh(color)).arg(sequence));
    chip->setStyleSheet(
        QStringLiteral("background-color:%1; border-radius:17px; "
                       "border:2px solid rgba(255,255,255,0.55); color:#fff; "
                       "font-weight:700; font-size:12px;")
            .arg(colorHex(color)));
    return chip;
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

SortingPage::SortingPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("sortingPage"));
    buildUi();
}

void SortingPage::buildUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(30, 22, 30, 26);
    root->setSpacing(14);

    auto* header = new QHBoxLayout();
    header->setSpacing(16);

    auto* titles = new QVBoxLayout();
    titles->setSpacing(3);
    breadcrumb_ = makeLabel(QStringLiteral("订单台 / 分拣"), "caption");
    breadcrumb_->setStyleSheet(QStringLiteral("color:#d99a55; letter-spacing:1px;"));
    titles->addWidget(breadcrumb_);
    auto* titleRow = new QHBoxLayout();
    titleRow->setSpacing(10);
    title_ = makeLabel(QStringLiteral("第 1 关 · 玻璃橱窗"), "sortingTitle");
    title_->setObjectName(QStringLiteral("sortingTitle"));
    title_->setStyleSheet(
        QStringLiteral("font-size:26px; font-weight:700; color:#fff5e9;"));
    titleRow->addWidget(title_);
    orderBadge_ = makeLabel(QStringLiteral("普通单"), "orderBadge");
    orderBadge_->setStyleSheet(
        QStringLiteral("color:#d8c4b4; background:#2b1d18; border:1px solid #4a3328; "
                       "border-radius:9px; padding:3px 9px; font-size:12px;"));
    titleRow->addWidget(orderBadge_, 0, Qt::AlignVCenter);
    titleRow->addStretch(1);
    titles->addLayout(titleRow);
    rewardLabel_ = makeLabel(QStringLiteral("基础报酬 ¥30"), "caption");
    titles->addWidget(rewardLabel_);
    header->addLayout(titles, 1);

    auto* balanceBox = new QFrame();
    balanceBox->setObjectName(QStringLiteral("softPanel"));
    auto* balanceLayout = new QVBoxLayout(balanceBox);
    balanceLayout->setContentsMargins(16, 8, 16, 8);
    balanceLayout->setSpacing(0);
    balanceLayout->addWidget(makeLabel(QStringLiteral("当前余额"), "caption"));
    balanceLabel_ = makeLabel(QStringLiteral("¥0"), "sortingBalance");
    balanceLabel_->setStyleSheet(
        QStringLiteral("color:#f3b35b; font-size:21px; font-weight:700;"));
    balanceLayout->addWidget(balanceLabel_);
    header->addWidget(balanceBox, 0, Qt::AlignVCenter);
    root->addLayout(header);

    auto* body = new QHBoxLayout();
    body->setSpacing(16);

    auto* boardCard = new QFrame();
    boardCard->setObjectName(QStringLiteral("card"));
    auto* boardLayout = new QVBoxLayout(boardCard);
    boardLayout->setContentsMargins(8, 8, 8, 8);
    board_ = new SortingBoardWidget();
    board_->setObjectName(QStringLiteral("boardWidget"));
    connect(board_, &SortingBoardWidget::tubeClicked, this, &SortingPage::onTubeClicked);
    boardLayout->addWidget(board_);
    body->addWidget(boardCard, 1);

    auto* side = new QFrame();
    side->setObjectName(QStringLiteral("card"));
    side->setFixedWidth(352);
    auto* sideLayout = new QVBoxLayout(side);
    sideLayout->setContentsMargins(20, 18, 20, 18);
    sideLayout->setSpacing(10);

    sideLayout->addWidget(makeLabel(QStringLiteral("本单任务"), "sectionTitle"));
    objectiveLabel_ = makeLabel(QString(), "muted");
    objectiveLabel_->setWordWrap(true);
    objectiveLabel_->setStyleSheet(QStringLiteral("font-size:13px;"));
    sideLayout->addWidget(objectiveLabel_);

    auto* rewardBox = new QFrame();
    rewardBox->setObjectName(QStringLiteral("softPanel"));
    auto* rewardLayout = new QVBoxLayout(rewardBox);
    rewardLayout->setContentsMargins(14, 10, 14, 10);
    rewardLayout->setSpacing(3);
    auto* baseLine = makeLabel(QStringLiteral("基础报酬    ¥30"), "caption");
    baseLine->setStyleSheet(QStringLiteral("color:#f0dec9; font-size:13px;"));
    baseLine->setObjectName(QStringLiteral("baseRewardHint"));
    rewardLayout->addWidget(baseLine);
    baseRewardHint_ = baseLine;
    auto* tipHint = makeLabel(QStringLiteral("偏好小费    待达成"), "caption");
    tipHint->setObjectName(QStringLiteral("tipRewardHint"));
    tipHint->setStyleSheet(QStringLiteral("color:#cbb5a2; font-size:12px;"));
    rewardLayout->addWidget(tipHint);
    tipRewardHint_ = tipHint;
    sideLayout->addWidget(rewardBox);

    auto* preference = new QFrame();
    preference->setObjectName(QStringLiteral("preferencePanel"));
    preference->setStyleSheet(
        QStringLiteral("QFrame#preferencePanel { background:#2a1b15; "
                       "border:1px solid #6b452c; border-left:4px solid #f3b35b; "
                       "border-radius:12px; }"));
    auto* preferenceLayout = new QVBoxLayout(preference);
    preferenceLayout->setContentsMargins(14, 10, 14, 10);
    preferenceLayout->setSpacing(4);
    auto* prefTitleRow = new QHBoxLayout();
    prefTitleRow->addWidget(
        makeLabel(QStringLiteral("顾客偏好 · 红色先、蓝色后"), "caption"));
    prefTitleRow->addStretch(1);
    preferenceStatus_ = makeLabel(QStringLiteral("待达成"), "preferenceStatusLabel");
    prefTitleRow->addWidget(preferenceStatus_);
    preferenceLayout->addLayout(prefTitleRow);
    preferenceDetail_ = makeLabel(QString(), "preferenceDetailLabel");
    preferenceDetail_->setWordWrap(true);
    preferenceDetail_->setStyleSheet(QStringLiteral("color:#d9c4b2; font-size:12px;"));
    preferenceLayout->addWidget(preferenceDetail_);
    preferencePanel_ = preference;
    sideLayout->addWidget(preference);
    preference->hide();

    auto* completionRow = new QHBoxLayout();
    completionRow->addWidget(makeLabel(QStringLiteral("烟花完成顺序"), "sectionTitle"));
    completionRow->addStretch(1);
    completionSummary_ = makeLabel(QStringLiteral("尚无成品"), "completionSummary");
    completionSummary_->setStyleSheet(QStringLiteral("color:#b9a08d; font-size:12px;"));
    completionRow->addWidget(completionSummary_);
    sideLayout->addLayout(completionRow);

    chipContainer_ = new QWidget();
    chipContainer_->setObjectName(QStringLiteral("completionChips"));
    chipContainer_->setMinimumHeight(38);
    chipLayout_ = new QHBoxLayout(chipContainer_);
    chipLayout_->setContentsMargins(0, 0, 0, 0);
    chipLayout_->setSpacing(6);
    sideLayout->addWidget(chipContainer_);

    sideLayout->addStretch(1);

    messageLabel_ = makeLabel(QString(), "sortingMessage");
    messageLabel_->setWordWrap(true);
    messageLabel_->hide();
    sideLayout->addWidget(messageLabel_);

    retryButton_ = new QPushButton(QStringLiteral("重试保存"));
    retryButton_->setObjectName(QStringLiteral("sortingRetryButton"));
    retryButton_->setCursor(Qt::PointingHandCursor);
    retryButton_->hide();
    connect(retryButton_, &QPushButton::clicked, this, &SortingPage::retrySaveRequested);
    sideLayout->addWidget(retryButton_);

    auto* historyRow = new QHBoxLayout();
    historyRow->setSpacing(8);
    undoButton_ = new QPushButton(QStringLiteral("撤销"));
    undoButton_->setObjectName(QStringLiteral("undoButton"));
    undoButton_->setCursor(Qt::PointingHandCursor);
    connect(undoButton_, &QPushButton::clicked, this, &SortingPage::undo);
    historyRow->addWidget(undoButton_);
    restartButton_ = new QPushButton(QStringLiteral("重开"));
    restartButton_->setObjectName(QStringLiteral("restartButton"));
    restartButton_->setCursor(Qt::PointingHandCursor);
    connect(restartButton_, &QPushButton::clicked, this, &SortingPage::restart);
    historyRow->addWidget(restartButton_);
    sideLayout->addLayout(historyRow);

    abandonButton_ = new QPushButton(QStringLiteral("放弃订单，回到订单台"));
    abandonButton_->setObjectName(QStringLiteral("abandonButton"));
    abandonButton_->setProperty("danger", true);
    abandonButton_->setCursor(Qt::PointingHandCursor);
    connect(abandonButton_, &QPushButton::clicked, this, &SortingPage::abandonRequested);
    sideLayout->addWidget(abandonButton_);

    deliverButton_ = new QPushButton(QStringLiteral("交货"));
    deliverButton_->setObjectName(QStringLiteral("deliverButton"));
    deliverButton_->setProperty("accent", true);
    deliverButton_->setMinimumHeight(50);
    deliverButton_->setCursor(Qt::PointingHandCursor);
    connect(deliverButton_, &QPushButton::clicked, this, [this]() {
        if (session_ != nullptr && session_->canDeliver()) {
            emit deliverRequested();
        }
    });
    sideLayout->addWidget(deliverButton_);

    body->addWidget(side);
    root->addLayout(body, 1);
}

void SortingPage::begin(const Puzzle& puzzle, bool lampOwned, int balance) {
    session_ = std::make_unique<SortingSession>(puzzle);
    balance_ = balance;

    board_->setSession(session_.get());
    board_->setLampOwned(lampOwned);
    clearSaveError();
    refresh();
    board_->refresh();
}

void SortingPage::setBalance(int balance) {
    balance_ = balance;
    if (balanceLabel_ != nullptr) {
        balanceLabel_->setText(money(balance_));
    }
}

void SortingPage::setMessage(const QString& text, bool error) {
    if (messageLabel_ == nullptr) {
        return;
    }
    if (text.isEmpty()) {
        messageLabel_->hide();
        return;
    }
    messageLabel_->setObjectName(QStringLiteral("sortingMessage"));
    messageLabel_->setProperty("error", error);
    repolish(messageLabel_);
    messageLabel_->setText(text);
    messageLabel_->show();
}

void SortingPage::showSaveError(const QString& error) {
    refresh();
    setMessage(
        QStringLiteral("交货已记录，但存档写入失败：%1\n请点击“重试保存”，成功后才会显示结算。")
            .arg(error),
        true);
    retryButton_->show();
}

void SortingPage::clearSaveError() {
    if (messageLabel_ != nullptr) {
        messageLabel_->hide();
        messageLabel_->clear();
    }
    if (retryButton_ != nullptr) {
        retryButton_->hide();
    }
}

void SortingPage::refreshCompletionChips() {
    clearLayout(chipLayout_);
    if (session_ == nullptr) {
        return;
    }
    const std::vector<Color>& order = session_->completionOrder();
    if (order.empty()) {
        auto* empty = makeLabel(QStringLiteral("做出第一件成品后显示在这里"), "chipPlaceholder");
        empty->setStyleSheet(QStringLiteral("color:#7f6a5b; font-size:12px;"));
        chipLayout_->addWidget(empty);
        chipLayout_->addStretch(1);
        return;
    }
    for (std::size_t index = 0; index < order.size(); ++index) {
        chipLayout_->addWidget(makeChip(order[index], static_cast<int>(index) + 1));
        if (index + 1 < order.size()) {
            auto* arrow = makeLabel(QStringLiteral("→"));
            arrow->setStyleSheet(QStringLiteral("color:#7f6a5b;"));
            chipLayout_->addWidget(arrow);
        }
    }
    chipLayout_->addStretch(1);
}

void SortingPage::refresh() {
    if (session_ == nullptr) {
        return;
    }
    const Puzzle& puzzle = session_->puzzle();
    title_->setText(QStringLiteral("第 %1 关 · %2")
                        .arg(puzzle.level)
                        .arg(levelTitle(puzzle.level)));
    breadcrumb_->setText(QStringLiteral("订单台 / 第 %1 关").arg(puzzle.level));
    orderBadge_->setText(orderTypeName(puzzle.type));
    balanceLabel_->setText(money(balance_));
    rewardLabel_->setText(
        puzzle.hasPreference()
            ? QStringLiteral("基础报酬 %1 · 偏好小费 %2")
                  .arg(money(puzzle.baseReward), money(puzzle.preferenceTip))
            : QStringLiteral("基础报酬 %1").arg(money(puzzle.baseReward)));
    baseRewardHint_->setText(
        QStringLiteral("基础报酬    %1").arg(money(puzzle.baseReward)));
    tipRewardHint_->setVisible(puzzle.hasPreference());

    if (puzzle.level == 1) {
        objectiveLabel_->setText(
            QStringLiteral("把彩球分拣成完整烟花。装满四颗同色球的那根管会直接变成烟花。"));
    } else if (puzzle.level == 2) {
        objectiveLabel_->setText(
            QStringLiteral("借用空管周转，把红、绿、蓝三种彩球分别做成烟花。"));
    } else if (puzzle.hasPreference()) {
        objectiveLabel_->setText(
            QStringLiteral("四种颜色都要做成烟花。顾客要求红色第一个、蓝色最后一个完成。"));
    } else {
        objectiveLabel_->setText(
            QStringLiteral("四种颜色都要做成烟花。这一单没有顺序偏好，做完即可交货。"));
    }

    // Preference card.
    const PreferenceStatus status = session_->preferenceStatus();
    preferencePanel_->setVisible(puzzle.hasPreference());
    if (puzzle.hasPreference()) {
        QString statusText;
        QString state;
        QString detail;
        switch (status) {
            case PreferenceStatus::Met:
                statusText = QStringLiteral("已达成 · 小费 +%1").arg(money(puzzle.preferenceTip));
                state = QStringLiteral("met");
                detail = QStringLiteral("红色第一、蓝色最后，交货时可领取小费。");
                break;
            case PreferenceStatus::Conflict:
                statusText = QStringLiteral("顺序冲突");
                state = QStringLiteral("conflict");
                if (!session_->completionOrder().empty() &&
                    session_->completionOrder().front() != Color::Red) {
                    detail = QStringLiteral("第一个成品不是红色，本单只能领取基础报酬。撤销可重试。");
                } else {
                    detail = QStringLiteral("蓝色提前做成了，本单只能领取基础报酬。撤销可重试。");
                }
                break;
            case PreferenceStatus::Pending:
            case PreferenceStatus::NotApplicable:
            default:
                statusText = QStringLiteral("待达成");
                state = QStringLiteral("pending");
                if (session_->completionOrder().empty()) {
                    detail = QStringLiteral("目标：红色第一个做成，蓝色最后一个做成。");
                } else {
                    detail = QStringLiteral("红色已占首位；蓝色要留到最后。");
                }
                break;
        }
        preferenceStatus_->setText(statusText);
        preferenceStatus_->setProperty("state", state);
        repolish(preferenceStatus_);
        preferenceDetail_->setText(detail);
        if (status == PreferenceStatus::Met) {
            tipRewardHint_->setText(
                QStringLiteral("偏好小费    +%1 · 已达成").arg(money(puzzle.preferenceTip)));
        } else if (status == PreferenceStatus::Conflict) {
            tipRewardHint_->setText(QStringLiteral("偏好小费    未获得 · 顺序冲突"));
        } else {
            tipRewardHint_->setText(
                QStringLiteral("偏好小费    +%1 · 待达成").arg(money(puzzle.preferenceTip)));
        }
    }

    const std::vector<Color>& order = session_->completionOrder();
    if (order.empty()) {
        completionSummary_->setText(QStringLiteral("尚无成品"));
    } else {
        QStringList names;
        for (Color color : order) {
            names.append(colorNameZh(color));
        }
        completionSummary_->setText(names.join(QStringLiteral(" → ")));
    }
    refreshCompletionChips();

    undoButton_->setEnabled(session_->canUndo());
    restartButton_->setEnabled(!session_->delivered());
    abandonButton_->setEnabled(!session_->delivered());
    deliverButton_->setEnabled(session_->canDeliver());

    if (session_->delivered()) {
        deliverButton_->setText(QStringLiteral("交货已登记"));
    } else if (session_->isSolved()) {
        const int total = puzzle.baseReward +
                          (session_->preferenceMet() ? puzzle.preferenceTip : 0);
        deliverButton_->setText(QStringLiteral("交货 · 获得 %1").arg(money(total)));
    } else {
        deliverButton_->setText(QStringLiteral("交货（做完所有烟花后开放）"));
    }
}

void SortingPage::onTubeClicked(int index) {
    if (session_ == nullptr || session_->delivered()) {
        return;
    }
    const MoveResult result = session_->clickTube(index);
    if (result.kind == MoveResult::Kind::Ignored) {
        return;
    }
    if (result.moved()) {
        board_->animateMove(result);
    } else {
        board_->refresh();
    }
    refresh();
}

void SortingPage::undo() {
    if (session_ == nullptr) {
        return;
    }
    board_->clearAnimations();
    if (session_->undo()) {
        setMessage(QString(), false);
        refresh();
        board_->refresh();
    }
}

void SortingPage::restart() {
    if (session_ == nullptr) {
        return;
    }
    board_->clearAnimations();
    session_->restart();
    setMessage(QString(), false);
    refresh();
    board_->refresh();
}

}  // namespace ui
