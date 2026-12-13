#include "ui/SortingPage.h"

#include "core/Levels.h"
#include "ui/SortingBoardWidget.h"
#include "ui/Theme.h"

#include <QAbstractItemView>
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

void setChallengeStatus(QLabel* label, const QString& text, const QString& state) {
    label->setText(text);
    if (label->property("state") != state) {
        label->setProperty("state", state);
        repolish(label);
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

    auto* boardCard = new QFrame();
    boardCard->setObjectName(QStringLiteral("card"));
    auto* boardLayout = new QVBoxLayout(boardCard);
    boardLayout->setContentsMargins(8, 8, 8, 8);
    board_ = new SortingBoardWidget();
    board_->setObjectName(QStringLiteral("boardWidget"));
    connect(board_, &SortingBoardWidget::tubeClicked, this, &SortingPage::onTubeClicked);
    boardLayout->addWidget(board_);
    connect(board_, &SortingBoardWidget::fireworkAnchorsChanged, this,
            &SortingPage::positionShapeSelectors);
    body->addWidget(boardCard, 1);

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

    auto* challengeBox = new QFrame();
    challengeBox->setObjectName(QStringLiteral("softPanel"));
    auto* challengeLayout = new QVBoxLayout(challengeBox);
    challengeLayout->setContentsMargins(12, 8, 12, 8);
    challengeLayout->setSpacing(4);
    auto* challengeTitleRow = new QHBoxLayout();
    challengeTitleRow->addWidget(makeLabel(QStringLiteral("挑战"), "caption"));
    challengeLockLabel_ = makeLabel(QStringLiteral("已锁定"), "challengeLockLabel");
    challengeLockLabel_->setToolTip(QStringLiteral("重开后可调整挑战"));
    challengeLockLabel_->setStyleSheet(
        QStringLiteral("color:#8c7462; font-size:11px;"));
    challengeTitleRow->addStretch(1);
    challengeTitleRow->addWidget(challengeLockLabel_);
    challengeLayout->addLayout(challengeTitleRow);

    timedCheck_ = new QCheckBox();
    timedCheck_->setObjectName(QStringLiteral("timedChallengeCheck"));
    timedCheck_->setToolTip(QStringLiteral("首次选球时开始计时"));
    timedCheck_->setCursor(Qt::PointingHandCursor);
    connect(timedCheck_, &QCheckBox::toggled, this,
            [this](bool) { applyChallengeSelection(); });
    challengeLayout->addWidget(timedCheck_);

    orderedCheck_ = new QCheckBox();
    orderedCheck_->setObjectName(QStringLiteral("orderChallengeCheck"));
    orderedCheck_->setCursor(Qt::PointingHandCursor);
    connect(orderedCheck_, &QCheckBox::toggled, this,
            [this](bool) { applyChallengeSelection(); });
    challengeLayout->addWidget(orderedCheck_);

    auto addStatus = [challengeLayout](const QString& name, QLabel* status) {
        auto* row = new QWidget();
        auto* layout = new QHBoxLayout(row);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(makeLabel(name, "caption"));
        layout->addStretch(1);
        layout->addWidget(status, 0, Qt::AlignVCenter);
        challengeLayout->addWidget(row);
        return row;
    };
    timerLabel_ = makeLabel(QString(), "sortingTimerLabel");
    timedStatusRow_ = addStatus(QStringLiteral("限时挑战"), timerLabel_);
    orderStatus_ = makeLabel(QString(), "preferenceStatusLabel");
    orderStatusRow_ = addStatus(QStringLiteral("顺序挑战"), orderStatus_);
    orderDetail_ = makeLabel(QString(), "preferenceDetailLabel");
    orderDetail_->setAlignment(Qt::AlignRight);
    orderDetail_->setStyleSheet(QStringLiteral("color:#d9c4b2; font-size:11px;"));
    challengeLayout->addWidget(orderDetail_);
    info->addWidget(challengeBox);

    completionPanel_ = new QWidget();
    auto* completionLayout = new QVBoxLayout(completionPanel_);
    completionLayout->setContentsMargins(0, 0, 0, 0);
    completionLayout->addWidget(makeLabel(QStringLiteral("完成顺序"), "sectionTitle"));

    auto* chips = new QWidget();
    chips->setObjectName(QStringLiteral("completionChips"));
    chipLayout_ = new QHBoxLayout(chips);
    chipLayout_->setContentsMargins(0, 0, 0, 0);
    chipLayout_->setSpacing(5);
    completionLayout->addWidget(chips);
    info->addWidget(completionPanel_);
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
        QStringLiteral("放弃本单并清除移球进度？"),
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
    clearShapeSelectors();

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
}

void SortingPage::refreshHeader() {
    const Puzzle& puzzle = session_->puzzle();
    title_->setText(QStringLiteral("第 %1 关 · %2")
                        .arg(puzzle.level)
                        .arg(levelTitle(puzzle.level)));
    orderBadge_->setText(orderTypeName(puzzle.type));
    balanceLabel_->setText(money(balance_));

    rewardLabel_->setText(QStringLiteral("基础报酬 %1").arg(money(puzzle.baseReward)));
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

    const int limit = fireworks::challengeTimeLimitSeconds(
        puzzle.level, ChallengeOptions{true, session_->challenges().ordered});
    timedCheck_->setText(QStringLiteral("限时 %1 秒 · +%2")
                             .arg(limit)
                             .arg(money(puzzle.challengeTip)));
    orderedCheck_->setText(QStringLiteral("红色第一、蓝色最后 · +%1")
                               .arg(money(puzzle.challengeTip)));
    challengeLockLabel_->setVisible(!editable);
}

void SortingPage::refreshTiming() {
    if (session_ == nullptr) {
        return;
    }
    const bool timed = session_->challenges().timed;
    timedStatusRow_->setVisible(timed);
    if (timed) {
        const QString elapsed = QStringLiteral("计时 %1 / %2 秒")
                                    .arg(session_->elapsedSeconds())
                                    .arg(session_->timeLimitSeconds());
        timerLabel_->setToolTip(elapsed);
        if (session_->timedOut()) {
            setChallengeStatus(timerLabel_, QStringLiteral("已超时"), QStringLiteral("conflict"));
        } else if (session_->isSolved()) {
            setChallengeStatus(timerLabel_,
                               QStringLiteral("已达成 · 小费 +%1")
                                   .arg(money(session_->puzzle().challengeTip)),
                               QStringLiteral("met"));
        } else {
            setChallengeStatus(timerLabel_, elapsed, QStringLiteral("pending"));
        }
    }
    if (session_->timerRunning() && !timerRefresh_->isActive()) {
        timerRefresh_->start();
    } else if (!session_->timerRunning() && timerRefresh_->isActive()) {
        timerRefresh_->stop();
    }
}

void SortingPage::refreshOrderPanel() {
    const bool ordered = session_->challenges().ordered;
    const OrderChallengeStatus status = session_->orderChallengeStatus();
    orderStatusRow_->setVisible(ordered);
    orderDetail_->setVisible(ordered && status == OrderChallengeStatus::Conflict);
    if (!ordered) {
        return;
    }

    switch (status) {
        case OrderChallengeStatus::Met:
            setChallengeStatus(orderStatus_,
                               QStringLiteral("已达成 · 小费 +%1")
                                   .arg(money(session_->puzzle().challengeTip)),
                               QStringLiteral("met"));
            break;
        case OrderChallengeStatus::Conflict:
            setChallengeStatus(orderStatus_, QStringLiteral("顺序冲突"), QStringLiteral("conflict"));
            orderDetail_->setText(session_->completionOrder().front() != Color::Red
                                      ? QStringLiteral("红色未排在第一发")
                                      : QStringLiteral("蓝色提前完成"));
            break;
        default:
            setChallengeStatus(orderStatus_, QStringLiteral("待达成"), QStringLiteral("pending"));
            break;
    }
}

void SortingPage::refreshCompletion() {
    const std::vector<Color>& order = session_->completionOrder();
    completionPanel_->setVisible(!order.empty());
    clearLayout(chipLayout_);
    for (std::size_t index = 0; index < order.size(); ++index) {
        chipLayout_->addWidget(makeChip(order[index], static_cast<int>(index) + 1));
        if (index + 1 < order.size()) {
            auto* arrow = makeLabel(QStringLiteral("→"));
            arrow->setStyleSheet(QStringLiteral("color:#7f6a5b;"));
            chipLayout_->addWidget(arrow);
        }
    }
    chipLayout_->addStretch(1);

    updateShapeSelectors();
}

void SortingPage::updateShapeSelectors() {
    std::vector<int> tubes;
    for (Color color : session_->completionOrder()) {
        const int tube = session_->completedTubeFor(color);
        if (tube >= 0) {
            tubes.push_back(tube);
        }
    }

    if (tubes != configTubes_) {
        rebuildShapeSelectors(tubes);
        configTubes_ = tubes;
    }
    positionShapeSelectors();
}

void SortingPage::clearShapeSelectors() {
    for (const auto& entry : shapeCombos_) {
        delete entry.second;
    }
    shapeCombos_.clear();
}

void SortingPage::rebuildShapeSelectors(const std::vector<int>& tubes) {
    clearShapeSelectors();

    const bool hasChoices = loadout_.starOwned || loadout_.textOwned;
    for (const int tube : tubes) {
        auto* combo = new QComboBox(board_);
        combo->setObjectName(QStringLiteral("shapeCombo%1").arg(tube));
        const Color color = session_->tubes()[static_cast<std::size_t>(tube)].front();
        combo->setAccessibleName(QStringLiteral("%1烟花形状").arg(colorNameZh(color)));
        combo->setStyleSheet(
            QStringLiteral("QComboBox { background:#241813; border:1px solid #805f43; "
                           "border-radius:7px; padding:2px 18px 2px 6px; font-size:12px; }"
                           "QComboBox::drop-down { width:18px; border:0; }"));
        combo->addItem(hasChoices ? QStringLiteral("随装备") : shapeName(FireworkShape::Circle),
                       static_cast<int>(FireworkShape::Default));
        if (hasChoices) {
            combo->addItem(shapeName(FireworkShape::Circle),
                           static_cast<int>(FireworkShape::Circle));
        }
        if (loadout_.starOwned) {
            combo->addItem(shapeName(FireworkShape::Star),
                           static_cast<int>(FireworkShape::Star));
        }
        if (loadout_.textOwned) {
            combo->addItem(QStringLiteral("文字 · %1").arg(loadout_.customText),
                           static_cast<int>(FireworkShape::Text));
        }
        combo->view()->setMinimumWidth(combo->sizeHint().width());
        const int current = combo->findData(static_cast<int>(session_->tubeShape(tube)));
        if (current >= 0) {
            combo->setCurrentIndex(current);
        }
        const auto updateTooltip = [this, combo]() {
            combo->setToolTip(combo->currentData().toInt() ==
                                      static_cast<int>(FireworkShape::Default)
                                  ? shapeName(loadout_.defaultShape())
                                  : combo->currentText());
        };
        updateTooltip();
        connect(combo, &QComboBox::currentIndexChanged, this,
                [this, tube, combo, updateTooltip](int index) {
                    updateTooltip();
                    const auto shape = static_cast<FireworkShape>(combo->itemData(index).toInt());
                    if (session_->setTubeShape(tube, shape)) {
                        emit runChanged();
                    }
                });
        shapeCombos_[tube] = combo;
    }
}

void SortingPage::positionShapeSelectors() {
    for (const auto& [tube, combo] : shapeCombos_) {
        const QRect bounds = board_->shapeSelectorRect(tube);
        if (!bounds.isEmpty()) {
            combo->setGeometry(bounds);
        }
        combo->setEnabled(!session_->delivered() && combo->count() > 1);
        combo->setVisible(!bounds.isEmpty());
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
        deliverButton_->setText(QStringLiteral("交货"));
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
