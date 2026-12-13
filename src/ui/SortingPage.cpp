#include "ui/SortingPage.h"

#include "core/Levels.h"
#include "ui/SortingBoardWidget.h"
#include "ui/Theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStyle>
#include <QTimer>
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
    chip->setFixedSize(30, 30);
    chip->setAlignment(Qt::AlignCenter);
    chip->setToolTip(QStringLiteral("%1 · 第 %2 发").arg(colorNameZh(color)).arg(sequence));
    chip->setAccessibleName(
        QStringLiteral("%1烟花，第%2发").arg(colorNameZh(color)).arg(sequence));
    chip->setStyleSheet(
        QStringLiteral("background-color:%1; border-radius:15px; "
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

QString timingHint(const Puzzle& puzzle, const ChallengeOptions& challenges,
                   bool timedOut) {
    if (!challenges.timed) {
        return QStringLiteral("限时小费    未选挑战");
    }
    if (timedOut) {
        return QStringLiteral("限时小费    已超时 · 未达成");
    }
    return QStringLiteral("限时小费    +%1 · 待达成").arg(money(puzzle.challengeTip));
}

QString orderHint(const Puzzle& puzzle, const ChallengeOptions& challenges,
                  OrderChallengeStatus status) {
    if (!puzzle.offersOrderChallenge || !challenges.ordered) {
        return QStringLiteral("顺序小费    未选挑战");
    }
    switch (status) {
        case OrderChallengeStatus::Met:
            return QStringLiteral("顺序小费    +%1 · 已达成").arg(money(puzzle.challengeTip));
        case OrderChallengeStatus::Conflict:
            return QStringLiteral("顺序小费    未达成 · 顺序冲突");
        case OrderChallengeStatus::Pending:
        case OrderChallengeStatus::NotApplicable:
        default:
            return QStringLiteral("顺序小费    +%1 · 待达成").arg(money(puzzle.challengeTip));
    }
}

}  // namespace

SortingPage::SortingPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("sortingPage"));
    buildUi();

    timerRefresh_ = new QTimer(this);
    timerRefresh_->setInterval(200);
    connect(timerRefresh_, &QTimer::timeout, this, &SortingPage::refreshTiming);
}

void SortingPage::buildUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(26, 18, 26, 20);
    root->setSpacing(12);

    auto* header = new QHBoxLayout();
    header->setSpacing(14);

    auto* titles = new QVBoxLayout();
    titles->setSpacing(2);
    breadcrumb_ = makeLabel(QStringLiteral("工作台 / 第 1 关"), "sortingBreadcrumb");
    breadcrumb_->setStyleSheet(QStringLiteral("color:#d99a55; letter-spacing:1px;"));
    titles->addWidget(breadcrumb_);
    auto* titleRow = new QHBoxLayout();
    titleRow->setSpacing(10);
    title_ = makeLabel(QStringLiteral("第 1 关 · 玻璃橱窗"), "sortingTitle");
    title_->setStyleSheet(
        QStringLiteral("font-size:25px; font-weight:700; color:#fff5e9;"));
    titleRow->addWidget(title_);
    orderBadge_ = makeLabel(QStringLiteral("普通单"), "orderBadge");
    orderBadge_->setStyleSheet(
        QStringLiteral("color:#d8c4b4; background:#2b1d18; border:1px solid #4a3328; "
                       "border-radius:9px; padding:3px 9px; font-size:12px;"));
    titleRow->addWidget(orderBadge_, 0, Qt::AlignVCenter);
    titleRow->addStretch(1);
    titles->addLayout(titleRow);
    rewardLabel_ = makeLabel(QStringLiteral("基础报酬 ¥30"), "sortingRewardLabel");
    rewardLabel_->setStyleSheet(QStringLiteral("color:#b9a08d; font-size:12px;"));
    titles->addWidget(rewardLabel_);
    header->addLayout(titles, 1);

    historyButton_ = new QPushButton(QStringLiteral("历史订单"));
    historyButton_->setObjectName(QStringLiteral("historyButton"));
    historyButton_->setCursor(Qt::PointingHandCursor);
    connect(historyButton_, &QPushButton::clicked, this, &SortingPage::historyRequested);
    header->addWidget(historyButton_, 0, Qt::AlignVCenter);

    shopButton_ = new QPushButton(QStringLiteral("外观商店"));
    shopButton_->setObjectName(QStringLiteral("sortingShopButton"));
    shopButton_->setCursor(Qt::PointingHandCursor);
    connect(shopButton_, &QPushButton::clicked, this, &SortingPage::shopRequested);
    header->addWidget(shopButton_, 0, Qt::AlignVCenter);

    auto* balanceBox = new QFrame();
    balanceBox->setObjectName(QStringLiteral("softPanel"));
    auto* balanceLayout = new QVBoxLayout(balanceBox);
    balanceLayout->setContentsMargins(14, 5, 14, 5);
    balanceLayout->setSpacing(0);
    balanceLayout->addWidget(makeLabel(QStringLiteral("当前余额"), "caption"));
    balanceLabel_ = makeLabel(QStringLiteral("¥0"), "sortingBalance");
    balanceLabel_->setStyleSheet(
        QStringLiteral("color:#f3b35b; font-size:20px; font-weight:700;"));
    balanceLayout->addWidget(balanceLabel_);
    header->addWidget(balanceBox, 0, Qt::AlignVCenter);
    root->addLayout(header);

    auto* body = new QHBoxLayout();
    body->setSpacing(14);

    auto* left = new QVBoxLayout();
    left->setSpacing(10);
    auto* boardCard = new QFrame();
    boardCard->setObjectName(QStringLiteral("card"));
    auto* boardLayout = new QVBoxLayout(boardCard);
    boardLayout->setContentsMargins(8, 8, 8, 8);
    board_ = new SortingBoardWidget();
    board_->setObjectName(QStringLiteral("boardWidget"));
    connect(board_, &SortingBoardWidget::tubeClicked, this, &SortingPage::onTubeClicked);
    boardLayout->addWidget(board_);
    left->addWidget(boardCard, 1);

    auto* shapeFrame = new QFrame();
    shapeFrame->setObjectName(QStringLiteral("softPanel"));
    auto* shapeOuter = new QVBoxLayout(shapeFrame);
    shapeOuter->setContentsMargins(14, 8, 14, 10);
    shapeOuter->setSpacing(5);
    auto* shapeTitleRow = new QHBoxLayout();
    shapeTitleRow->addWidget(makeLabel(QStringLiteral("逐筒编排"), "caption"));
    auto* shapeHint = makeLabel(
        QStringLiteral("交货前为每筒选形状；不选就按默认形状燃放"), "caption");
    shapeHint->setStyleSheet(QStringLiteral("color:#8c7462; font-size:11px;"));
    shapeTitleRow->addWidget(shapeHint);
    shapeTitleRow->addStretch(1);
    shapeOuter->addLayout(shapeTitleRow);
    auto* shapeContent = new QWidget();
    shapeLayout_ = new QVBoxLayout(shapeContent);
    shapeLayout_->setContentsMargins(0, 0, 0, 0);
    shapeLayout_->setSpacing(4);
    shapeOuter->addWidget(shapeContent);
    shapeEmptyLabel_ = makeLabel(QStringLiteral("做出第一件成品后，可在这里为它选形状。"),
                                 "shapeEmptyLabel");
    shapeEmptyLabel_->setStyleSheet(QStringLiteral("color:#7f6a5b; font-size:11px;"));
    shapeLayout_->addWidget(shapeEmptyLabel_);
    shapePanel_ = shapeFrame;
    left->addWidget(shapeFrame);
    body->addLayout(left, 1);

    auto* side = new QFrame();
    side->setObjectName(QStringLiteral("card"));
    side->setFixedWidth(378);
    auto* sideLayout = new QVBoxLayout(side);
    sideLayout->setContentsMargins(14, 12, 14, 12);
    sideLayout->setSpacing(8);

    auto* scroll = new QScrollArea();
    scroll->setObjectName(QStringLiteral("sortingSideScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(
        QStringLiteral("QScrollArea { background: transparent; border: none; } "
                       "QScrollArea > QWidget > QWidget { background: transparent; }"));
    auto* scrollContent = new QWidget();
    auto* info = new QVBoxLayout(scrollContent);
    info->setContentsMargins(2, 0, 2, 0);
    info->setSpacing(8);

    info->addWidget(makeLabel(QStringLiteral("本单任务"), "sectionTitle"));
    objectiveLabel_ = makeLabel(QString(), "sortingObjective");
    objectiveLabel_->setWordWrap(true);
    objectiveLabel_->setStyleSheet(QStringLiteral("font-size:12px; color:#cbb5a2;"));
    info->addWidget(objectiveLabel_);

    auto* rewardBox = new QFrame();
    rewardBox->setObjectName(QStringLiteral("softPanel"));
    auto* rewardLayout = new QVBoxLayout(rewardBox);
    rewardLayout->setContentsMargins(12, 8, 12, 8);
    rewardLayout->setSpacing(2);
    baseRewardHint_ = makeLabel(QStringLiteral("基础报酬    ¥30"), "baseRewardHint");
    baseRewardHint_->setStyleSheet(QStringLiteral("color:#f0dec9; font-size:12px;"));
    rewardLayout->addWidget(baseRewardHint_);
    timingRewardHint_ = makeLabel(QStringLiteral("限时小费    未选挑战"), "timingRewardHint");
    timingRewardHint_->setStyleSheet(QStringLiteral("color:#cbb5a2; font-size:12px;"));
    rewardLayout->addWidget(timingRewardHint_);
    tipRewardHint_ = makeLabel(QStringLiteral("顺序小费    未选挑战"), "tipRewardHint");
    tipRewardHint_->setStyleSheet(QStringLiteral("color:#cbb5a2; font-size:12px;"));
    rewardLayout->addWidget(tipRewardHint_);
    info->addWidget(rewardBox);

    auto* challengeBox = new QFrame();
    challengeBox->setObjectName(QStringLiteral("softPanel"));
    auto* challengeLayout = new QVBoxLayout(challengeBox);
    challengeLayout->setContentsMargins(12, 8, 12, 8);
    challengeLayout->setSpacing(4);
    auto* challengeTitleRow = new QHBoxLayout();
    challengeTitleRow->addWidget(makeLabel(QStringLiteral("挑战"), "caption"));
    challengeLockLabel_ = makeLabel(QStringLiteral("首次选球后锁定"), "challengeLockLabel");
    challengeLockLabel_->setStyleSheet(
        QStringLiteral("color:#8c7462; font-size:11px;"));
    challengeTitleRow->addStretch(1);
    challengeTitleRow->addWidget(challengeLockLabel_);
    challengeLayout->addLayout(challengeTitleRow);

    timedCheck_ = new QCheckBox(QStringLiteral("限时挑战 · 小费 +¥10"));
    timedCheck_->setObjectName(QStringLiteral("timedChallengeCheck"));
    timedCheck_->setCursor(Qt::PointingHandCursor);
    connect(timedCheck_, &QCheckBox::toggled, this,
            [this](bool) { applyChallengeSelection(); });
    challengeLayout->addWidget(timedCheck_);

    timedLimitLabel_ = makeLabel(QString(), "timedLimitLabel");
    timedLimitLabel_->setStyleSheet(QStringLiteral("color:#9b8467; font-size:11px;"));
    challengeLayout->addWidget(timedLimitLabel_);

    orderedCheck_ = new QCheckBox(QStringLiteral("顺序挑战 · 红先蓝后 +¥10"));
    orderedCheck_->setObjectName(QStringLiteral("orderChallengeCheck"));
    orderedCheck_->setCursor(Qt::PointingHandCursor);
    connect(orderedCheck_, &QCheckBox::toggled, this,
            [this](bool) { applyChallengeSelection(); });
    challengeLayout->addWidget(orderedCheck_);

    timerLabel_ = makeLabel(QStringLiteral("未开启限时挑战"), "sortingTimerLabel");
    timerLabel_->setStyleSheet(
        QStringLiteral("color:#f3d7b2; font-size:12px; font-weight:600;"));
    challengeLayout->addWidget(timerLabel_);

    timeoutLabel_ = makeLabel(
        QStringLiteral("已超时 · 仍可交货，只是失去限时小费"), "timeoutLabel");
    timeoutLabel_->setStyleSheet(QStringLiteral("color:#ffc1b8; font-size:11px;"));
    timeoutLabel_->hide();
    challengeLayout->addWidget(timeoutLabel_);
    info->addWidget(challengeBox);

    auto* orderPanel = new QFrame();
    orderPanel->setObjectName(QStringLiteral("preferencePanel"));
    orderPanel->setStyleSheet(
        QStringLiteral("QFrame#preferencePanel { background:#2a1b15; "
                       "border:1px solid #6b452c; border-left:4px solid #f3b35b; "
                       "border-radius:12px; }"));
    auto* orderLayout = new QVBoxLayout(orderPanel);
    orderLayout->setContentsMargins(12, 8, 12, 8);
    orderLayout->setSpacing(3);
    auto* orderTitleRow = new QHBoxLayout();
    orderTitleRow->addWidget(
        makeLabel(QStringLiteral("顾客顺序 · 红色先、蓝色后"), "caption"));
    orderTitleRow->addStretch(1);
    orderStatus_ = makeLabel(QStringLiteral("未选挑战"), "preferenceStatusLabel");
    orderTitleRow->addWidget(orderStatus_);
    orderLayout->addLayout(orderTitleRow);
    orderDetail_ = makeLabel(QString(), "preferenceDetailLabel");
    orderDetail_->setWordWrap(true);
    orderDetail_->setStyleSheet(QStringLiteral("color:#d9c4b2; font-size:11px;"));
    orderLayout->addWidget(orderDetail_);
    orderPanel_ = orderPanel;
    info->addWidget(orderPanel);

    auto* completionRow = new QHBoxLayout();
    completionRow->addWidget(makeLabel(QStringLiteral("烟花完成顺序"), "sectionTitle"));
    completionRow->addStretch(1);
    completionSummary_ = makeLabel(QStringLiteral("尚无成品"), "completionSummary");
    completionSummary_->setStyleSheet(QStringLiteral("color:#b9a08d; font-size:11px;"));
    completionRow->addWidget(completionSummary_);
    info->addLayout(completionRow);

    chipContainer_ = new QWidget();
    chipContainer_->setObjectName(QStringLiteral("completionChips"));
    chipContainer_->setMinimumHeight(32);
    chipLayout_ = new QHBoxLayout(chipContainer_);
    chipLayout_->setContentsMargins(0, 0, 0, 0);
    chipLayout_->setSpacing(5);
    info->addWidget(chipContainer_);
    info->addStretch(1);

    scroll->setWidget(scrollContent);
    sideLayout->addWidget(scroll, 1);

    messageLabel_ = makeLabel(QString(), "sortingMessage");
    messageLabel_->setWordWrap(true);
    messageLabel_->hide();
    sideLayout->addWidget(messageLabel_);

    saveErrorLabel_ = makeLabel(QString(), "sortingSaveError");
    saveErrorLabel_->setWordWrap(true);
    saveErrorLabel_->setProperty("error", true);
    saveErrorLabel_->hide();
    sideLayout->addWidget(saveErrorLabel_);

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

    abandonButton_ = new QPushButton(QStringLiteral("放弃订单"));
    abandonButton_->setObjectName(QStringLiteral("abandonButton"));
    abandonButton_->setProperty("danger", true);
    abandonButton_->setCursor(Qt::PointingHandCursor);
    connect(abandonButton_, &QPushButton::clicked, this, [this]() {
        if (abandonPrompt_ == nullptr) {
            return;
        }
        abandonButton_->hide();
        abandonPrompt_->show();
    });
    sideLayout->addWidget(abandonButton_);

    abandonPrompt_ = new QFrame();
    abandonPrompt_->setObjectName(QStringLiteral("abandonPrompt"));
    abandonPrompt_->setStyleSheet(
        QStringLiteral("QFrame#abandonPrompt { background:#2b1815; "
                       "border:1px solid #7a352c; border-radius:10px; }"));
    auto* promptLayout = new QVBoxLayout(abandonPrompt_);
    promptLayout->setContentsMargins(10, 8, 10, 8);
    promptLayout->setSpacing(6);
    auto* promptText = makeLabel(
        QStringLiteral("确定放弃本单？移球进度会清除，余额和关卡进度不变。"),
        "abandonPromptText");
    promptText->setWordWrap(true);
    promptText->setStyleSheet(QStringLiteral("color:#f0cfc7; font-size:11px;"));
    promptLayout->addWidget(promptText);
    auto* promptRow = new QHBoxLayout();
    promptRow->setSpacing(6);
    abandonConfirmButton_ = new QPushButton(QStringLiteral("确认放弃"));
    abandonConfirmButton_->setObjectName(QStringLiteral("abandonConfirmButton"));
    abandonConfirmButton_->setProperty("danger", true);
    abandonConfirmButton_->setCursor(Qt::PointingHandCursor);
    connect(abandonConfirmButton_, &QPushButton::clicked, this, [this]() {
        abandonPrompt_->hide();
        abandonButton_->show();
        emit abandonRequested();
    });
    promptRow->addWidget(abandonConfirmButton_);
    abandonCancelButton_ = new QPushButton(QStringLiteral("取消"));
    abandonCancelButton_->setObjectName(QStringLiteral("abandonCancelButton"));
    abandonCancelButton_->setCursor(Qt::PointingHandCursor);
    connect(abandonCancelButton_, &QPushButton::clicked, this, [this]() {
        abandonPrompt_->hide();
        abandonButton_->show();
    });
    promptRow->addWidget(abandonCancelButton_);
    promptLayout->addLayout(promptRow);
    abandonPrompt_->hide();
    sideLayout->addWidget(abandonPrompt_);

    deliverButton_ = new QPushButton(QStringLiteral("交货"));
    deliverButton_->setObjectName(QStringLiteral("deliverButton"));
    deliverButton_->setProperty("accent", true);
    deliverButton_->setMinimumHeight(46);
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

void SortingPage::setSession(SortingSession* session) {
    session_ = session;
    configTubes_.clear();
    shapeCombos_.clear();
    clearLayout(shapeLayout_);
    shapeEmptyLabel_ = makeLabel(
        QStringLiteral("做出第一件成品后，可在这里为它选形状。"), "shapeEmptyLabel");
    shapeEmptyLabel_->setStyleSheet(QStringLiteral("color:#7f6a5b; font-size:11px;"));
    shapeLayout_->addWidget(shapeEmptyLabel_);

    clearSaveError();
    setMessage(QString(), false);
    if (abandonPrompt_ != nullptr) {
        abandonPrompt_->hide();
        abandonButton_->show();
    }
    board_->setSession(session);
    refresh();
}

void SortingPage::setBalance(int balance) {
    balance_ = balance;
    if (balanceLabel_ != nullptr) {
        balanceLabel_->setText(money(balance_));
    }
}

void SortingPage::setLoadout(const Loadout& loadout) {
    const bool same = loadout_.starOwned == loadout.starOwned &&
                      loadout_.starEquipped == loadout.starEquipped &&
                      loadout_.textOwned == loadout.textOwned &&
                      loadout_.customText == loadout.customText;
    loadout_ = loadout;
    if (!same) {
        // Combo entries depend on owned shapes and on the default shape.
        configTubes_.clear();
        refresh();
    }
}

void SortingPage::refresh() {
    if (session_ == nullptr) {
        return;
    }
    refreshHeader();
    refreshChallenges();
    refreshTiming();
    refreshOrderPanel();
    refreshCompletion();
    refreshButtons();
    if (session_->timerRunning() && !timerRefresh_->isActive()) {
        timerRefresh_->start();
    } else if (!session_->timerRunning() && timerRefresh_->isActive()) {
        timerRefresh_->stop();
    }
}

void SortingPage::refreshHeader() {
    const Puzzle& puzzle = session_->puzzle();
    title_->setText(QStringLiteral("第 %1 关 · %2")
                        .arg(puzzle.level)
                        .arg(levelTitle(puzzle.level)));
    breadcrumb_->setText(QStringLiteral("工作台 / 第 %1 关").arg(puzzle.level));
    orderBadge_->setText(orderTypeName(puzzle.type));
    balanceLabel_->setText(money(balance_));

    QString challengeText = QStringLiteral("基础报酬 %1").arg(money(puzzle.baseReward));
    if (session_->challenges().timed) {
        challengeText += QStringLiteral(" · 限时 +%1").arg(money(puzzle.challengeTip));
    }
    if (puzzle.offersOrderChallenge && session_->challenges().ordered) {
        challengeText += QStringLiteral(" · 顺序 +%1").arg(money(puzzle.challengeTip));
    }
    rewardLabel_->setText(challengeText);
    baseRewardHint_->setText(
        QStringLiteral("基础报酬    %1").arg(money(puzzle.baseReward)));

    if (puzzle.level == 1) {
        objectiveLabel_->setText(
            QStringLiteral("把彩球分拣成完整烟花。装满四颗同色球的那根管会直接变成烟花。"));
    } else if (puzzle.level == 2) {
        objectiveLabel_->setText(
            QStringLiteral("借用空管周转，把红、绿、蓝三种彩球分别做成烟花。"));
    } else if (session_->challenges().ordered) {
        objectiveLabel_->setText(
            QStringLiteral("四种颜色都要做成烟花。挑战要求红色第一个、蓝色最后一个完成。"));
    } else {
        objectiveLabel_->setText(
            QStringLiteral("四种颜色都要做成烟花。勾选挑战可额外赚取小费。"));
    }
}

void SortingPage::refreshChallenges() {
    const Puzzle& puzzle = session_->puzzle();
    const bool editable = session_->canChangeChallenges();

    const QSignalBlocker timedBlocker(timedCheck_);
    const QSignalBlocker orderedBlocker(orderedCheck_);
    timedCheck_->setChecked(session_->challenges().timed);
    orderedCheck_->setChecked(session_->challenges().ordered);
    timedCheck_->setEnabled(editable);
    orderedCheck_->setEnabled(editable);
    orderedCheck_->setVisible(puzzle.offersOrderChallenge);

    if (puzzle.level == 1) {
        timedLimitLabel_->setText(QStringLiteral("本关限时 30 秒"));
    } else if (puzzle.level == 2) {
        timedLimitLabel_->setText(QStringLiteral("本关限时 60 秒"));
    } else {
        timedLimitLabel_->setText(
            QStringLiteral("本关限时 90 秒；同时选顺序挑战为 120 秒"));
    }
    challengeLockLabel_->setText(
        editable ? QStringLiteral("首次选球后锁定 · 重开可改")
                 : QStringLiteral("已锁定 · 重开可改"));

    timingRewardHint_->setText(
        timingHint(puzzle, session_->challenges(), session_->timedOut()));
    tipRewardHint_->setText(orderHint(puzzle, session_->challenges(),
                                      session_->orderChallengeStatus()));
}

void SortingPage::refreshTiming() {
    if (session_ == nullptr) {
        return;
    }
    const int limit = session_->timeLimitSeconds();
    const bool timed = session_->challenges().timed;
    const bool timedOut = session_->timedOut();

    if (!timed) {
        timerLabel_->setText(QStringLiteral("未开启限时挑战"));
    } else if (timedOut) {
        timerLabel_->setText(
            QStringLiteral("已超时 · 限时 %1 秒").arg(limit));
    } else if (!session_->challengesLocked()) {
        timerLabel_->setText(
            QStringLiteral("计时 0 / %1 秒（首次选球开始）").arg(limit));
    } else {
        timerLabel_->setText(QStringLiteral("计时 %1 / %2 秒")
                                 .arg(session_->elapsedSeconds())
                                 .arg(limit));
    }
    timeoutLabel_->setVisible(timed && timedOut);
    timingRewardHint_->setText(
        timingHint(session_->puzzle(), session_->challenges(), timedOut));
    if (session_->timerRunning() && !timerRefresh_->isActive()) {
        timerRefresh_->start();
    } else if (!session_->timerRunning() && timerRefresh_->isActive()) {
        timerRefresh_->stop();
    }
}

void SortingPage::refreshOrderPanel() {
    const Puzzle& puzzle = session_->puzzle();
    orderPanel_->setVisible(puzzle.offersOrderChallenge);
    if (!puzzle.offersOrderChallenge) {
        return;
    }

    if (!session_->challenges().ordered) {
        orderStatus_->setText(QStringLiteral("未选挑战"));
        orderStatus_->setProperty("state", QStringLiteral("pending"));
        orderDetail_->setText(
            QStringLiteral("勾选顺序挑战后，红色须第一个完成、蓝色须最后一个完成，小费 +¥10。"));
        repolish(orderStatus_);
        return;
    }

    const OrderChallengeStatus status = session_->orderChallengeStatus();
    switch (status) {
        case OrderChallengeStatus::Met:
            orderStatus_->setText(
                QStringLiteral("已达成 · 小费 +%1").arg(money(puzzle.challengeTip)));
            orderStatus_->setProperty("state", QStringLiteral("met"));
            orderDetail_->setText(QStringLiteral("红色第一、蓝色最后，交货时可领取小费。"));
            break;
        case OrderChallengeStatus::Conflict:
            orderStatus_->setText(QStringLiteral("顺序冲突"));
            orderStatus_->setProperty("state", QStringLiteral("conflict"));
            if (!session_->completionOrder().empty() &&
                session_->completionOrder().front() != Color::Red) {
                orderDetail_->setText(
                    QStringLiteral("第一个成品不是红色，本单只能领取基础报酬。撤销可重试。"));
            } else {
                orderDetail_->setText(
                    QStringLiteral("蓝色提前做成了，本单只能领取基础报酬。撤销可重试。"));
            }
            break;
        case OrderChallengeStatus::Pending:
        case OrderChallengeStatus::NotApplicable:
        default:
            orderStatus_->setText(QStringLiteral("待达成"));
            orderStatus_->setProperty("state", QStringLiteral("pending"));
            orderDetail_->setText(
                session_->completionOrder().empty()
                    ? QStringLiteral("目标：红色第一个做成，蓝色最后一个做成。")
                    : QStringLiteral("红色已占首位；蓝色要留到最后。"));
            break;
    }
    repolish(orderStatus_);
}

void SortingPage::refreshCompletion() {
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

    clearLayout(chipLayout_);
    if (order.empty()) {
        auto* empty = makeLabel(QStringLiteral("做出第一件成品后显示在这里"), "chipPlaceholder");
        empty->setStyleSheet(QStringLiteral("color:#7f6a5b; font-size:11px;"));
        chipLayout_->addWidget(empty);
        chipLayout_->addStretch(1);
    } else {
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

    updateShapeRows();
}

void SortingPage::updateShapeRows() {
    std::vector<int> tubes;
    for (Color color : session_->completionOrder()) {
        const int tube = session_->completedTubeFor(color);
        if (tube >= 0) {
            tubes.push_back(tube);
        }
    }

    if (tubes != configTubes_) {
        rebuildShapeRows(tubes);
        configTubes_ = tubes;
        return;
    }

    for (const auto& entry : shapeCombos_) {
        QComboBox* combo = entry.second;
        const FireworkShape shape = session_->tubeShape(entry.first);
        const QSignalBlocker blocker(combo);
        int index = combo->findData(static_cast<int>(shape));
        if (index < 0) {
            index = combo->findData(static_cast<int>(FireworkShape::Default));
        }
        if (index >= 0) {
            combo->setCurrentIndex(index);
        }
    }
}

void SortingPage::rebuildShapeRows(const std::vector<int>& tubes) {
    clearLayout(shapeLayout_);
    shapeCombos_.clear();

    if (tubes.empty()) {
        shapeEmptyLabel_ = makeLabel(
            QStringLiteral("做出第一件成品后，可在这里为它选形状。"), "shapeEmptyLabel");
        shapeEmptyLabel_->setStyleSheet(QStringLiteral("color:#7f6a5b; font-size:11px;"));
        shapeLayout_->addWidget(shapeEmptyLabel_);
        return;
    }

    for (std::size_t sequence = 0; sequence < tubes.size(); ++sequence) {
        const int tube = tubes[sequence];
        const Color color = session_->tubes()[static_cast<std::size_t>(tube)].front();

        auto* row = new QWidget();
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(8);

        auto* dot = new QLabel();
        dot->setFixedSize(10, 10);
        dot->setStyleSheet(QStringLiteral("background-color:%1; border-radius:5px;")
                               .arg(colorHex(color)));
        rowLayout->addWidget(dot, 0, Qt::AlignVCenter);

        auto* label = makeLabel(
            QStringLiteral("第 %1 发 · %2").arg(sequence + 1).arg(colorNameZh(color)),
            nullptr);
        label->setStyleSheet(QStringLiteral("color:#e7d3c2; font-size:11px;"));
        label->setMinimumWidth(76);
        rowLayout->addWidget(label);

        auto* combo = new QComboBox();
        combo->setObjectName(QStringLiteral("shapeCombo%1").arg(tube));
        combo->setMinimumHeight(26);
        combo->setStyleSheet(
            QStringLiteral("QComboBox { background:#241813; border:1px solid #4a3328; "
                           "border-radius:7px; padding:2px 8px; font-size:11px; }"));
        combo->addItem(QStringLiteral("默认 · %1").arg(shapeName(loadout_.defaultShape())),
                       static_cast<int>(FireworkShape::Default));
        combo->addItem(shapeName(FireworkShape::Circle),
                       static_cast<int>(FireworkShape::Circle));
        if (loadout_.starOwned) {
            combo->addItem(shapeName(FireworkShape::Star),
                           static_cast<int>(FireworkShape::Star));
        }
        if (loadout_.textOwned) {
            combo->addItem(
                QStringLiteral("文字 · %1").arg(loadout_.customText),
                static_cast<int>(FireworkShape::Text));
        }
        const int current =
            combo->findData(static_cast<int>(session_->tubeShape(tube)));
        if (current >= 0) {
            combo->setCurrentIndex(current);
        }
        connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this, tube, combo](int index) {
                    const FireworkShape shape = static_cast<FireworkShape>(
                        combo->itemData(index).toInt());
                    if (session_ != nullptr && session_->setTubeShape(tube, shape)) {
                        refreshButtons();
                        emit runChanged();
                    }
                });
        rowLayout->addWidget(combo, 1);
        shapeLayout_->addWidget(row);
        shapeCombos_[tube] = combo;
    }
}

void SortingPage::refreshButtons() {
    undoButton_->setEnabled(session_->canUndo());
    restartButton_->setEnabled(!session_->delivered());
    abandonButton_->setEnabled(!session_->delivered());
    deliverButton_->setEnabled(session_->canDeliver());

    const Puzzle& puzzle = session_->puzzle();
    if (session_->delivered()) {
        deliverButton_->setText(QStringLiteral("交货已登记"));
        return;
    }
    if (!session_->isSolved()) {
        deliverButton_->setText(QStringLiteral("交货（做完所有烟花后开放）"));
        return;
    }
    int total = puzzle.baseReward;
    if (session_->challenges().timed && !session_->timedOut()) {
        total += puzzle.challengeTip;
    }
    if (session_->challenges().ordered && session_->orderChallengeMet()) {
        total += puzzle.challengeTip;
    }
    deliverButton_->setText(QStringLiteral("交货 · 获得 %1").arg(money(total)));
}

void SortingPage::setMessage(const QString& text, bool error) {
    if (messageLabel_ == nullptr) {
        return;
    }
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

void SortingPage::showSaveError(const QString& error) {
    refresh();
    historyButton_->setEnabled(false);
    shopButton_->setEnabled(false);
    saveErrorLabel_->setText(
        QStringLiteral("交货已记录，但存档写入失败：%1\n请点击“重试保存”，成功后才会显示结算。")
            .arg(error));
    saveErrorLabel_->show();
    retryButton_->show();
}

void SortingPage::showAutoSaveError(const QString& error) {
    saveErrorLabel_->setText(
        QStringLiteral("自动保存失败：%1\n请点击“重试保存”，否则退出后本局进度会丢失。")
            .arg(error));
    saveErrorLabel_->show();
    retryButton_->show();
}

void SortingPage::clearSaveError() {
    historyButton_->setEnabled(true);
    shopButton_->setEnabled(true);
    if (saveErrorLabel_ != nullptr) {
        saveErrorLabel_->hide();
        saveErrorLabel_->clear();
    }
    if (retryButton_ != nullptr) {
        retryButton_->hide();
    }
}

void SortingPage::onTubeClicked(int index) {
    if (session_ == nullptr) {
        return;
    }
    if (session_->delivered()) {
        return;
    }
    const MoveResult result = session_->clickTube(index);
    if (result.kind == MoveResult::Kind::Ignored) {
        return;
    }
    if (result.kind == MoveResult::Kind::Selected) {
        // The first valid pick locks the challenges and starts the clock.
        setMessage(QString(), false);
    }
    if (result.moved()) {
        board_->animateMove(result);
    } else {
        board_->refresh();
    }
    refresh();
    emit runChanged();
}

void SortingPage::applyChallengeSelection() {
    if (session_ == nullptr || !session_->canChangeChallenges()) {
        refreshChallenges();
        return;
    }
    ChallengeOptions options;
    options.timed = timedCheck_->isChecked();
    options.ordered = orderedCheck_->isChecked();
    if (session_->setChallenges(options)) {
        refresh();
        emit runChanged();
    } else {
        refreshChallenges();
    }
}

void SortingPage::undo() {
    if (session_ == nullptr) {
        return;
    }
    board_->clearAnimations();
    if (session_->undo()) {
        setMessage(QString(), false);
        if (abandonPrompt_ != nullptr) {
            abandonPrompt_->hide();
            abandonButton_->show();
        }
        refresh();
        board_->refresh();
        emit runChanged();
    }
}

void SortingPage::restart() {
    if (session_ == nullptr) {
        return;
    }
    board_->clearAnimations();
    if (!session_->restart()) {
        return;
    }
    setMessage(QString(), false);
    if (abandonPrompt_ != nullptr) {
        abandonPrompt_->hide();
        abandonButton_->show();
    }
    refresh();
    board_->refresh();
    emit runChanged();
}

}  // namespace ui
