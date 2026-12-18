#include "ui/SortingPage.h"

#include "core/Levels.h"
#include "ui/SortingBoardWidget.h"
#include "ui/Theme.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include "ui/FireworksWidget.h"
#include <QRandomGenerator>
#include <QPainter>
#include <QCheckBox>
#include <QShortcut>
#include <QFrame>
#include <QGridLayout>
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

constexpr int kCompletionChipsPerRow = 5;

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
    chip->setObjectName(QStringLiteral("completionChip%1").arg(sequence));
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

const std::vector<std::string>& SortingPage::Loadout::phrasesFor(
    const std::string& id) const {
    static const std::vector<std::string> empty;
    const auto found = textPhrases.find(id);
    return found == textPhrases.end() ? empty : found->second;
}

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
    title_ = makeLabel(QStringLiteral("第 1 关 · 玻璃橱窗"), "sortingTitle");
    title_->setStyleSheet(
        QStringLiteral("font-size:25px; font-weight:700; color:#fff5e9;"));
    titles->addWidget(title_);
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
    chipLayout_ = new QGridLayout(chips);
    chipLayout_->setContentsMargins(0, 0, 0, 0);
    chipLayout_->setHorizontalSpacing(5);
    chipLayout_->setVerticalSpacing(2);
    chipLayout_->setAlignment(Qt::AlignLeft);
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

void SortingPage::setBalance(qint64 balance) {
    balance_ = balance;
    if (balanceLabel_ != nullptr) {
        balanceLabel_->setText(money(balance_));
    }
}

void SortingPage::setLoadout(const Loadout& loadout) {
    const bool same = loadout_.sakura == loadout.sakura && loadout_.letter == loadout.letter &&
                      loadout_.sakuraEquipped == loadout.sakuraEquipped &&
                      loadout_.letterFirst == loadout.letterFirst &&
                      loadout_.starOwned == loadout.starOwned &&
                      loadout_.starEquipped == loadout.starEquipped &&
                      loadout_.textOwned == loadout.textOwned &&
                      loadout_.textPhrases == loadout.textPhrases;
    loadout_ = loadout;
    if (!same) {
        // Badges depend on owned shapes and on the default shape.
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
    orderedCheck_->setText(
        QStringLiteral("%1第一、%2最后 · +%3")
            .arg(colorNameZh(puzzle.orderFirstColor),
                 colorNameZh(puzzle.orderLastColor),
                 money(puzzle.challengeTip)));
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
            orderDetail_->setText(
                session_->completionOrder().front() != session_->puzzle().orderFirstColor
                    ? QStringLiteral("%1未排在第一发")
                          .arg(colorNameZh(session_->puzzle().orderFirstColor))
                    : QStringLiteral("%1提前完成")
                          .arg(colorNameZh(session_->puzzle().orderLastColor)));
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
    for (int index = 0; index < static_cast<int>(order.size()); ++index) {
        const bool returning = index >= kCompletionChipsPerRow;
        const int row = returning ? 2 : 0;
        const int position = returning ? 2 * kCompletionChipsPerRow - 1 - index
                                       : index;
        const int column = 2 * position;
        if (index > 0) {
            const bool turn = index == kCompletionChipsPerRow;
            auto* arrow = makeLabel(
                turn ? QStringLiteral("↓")
                     : returning ? QStringLiteral("←") : QStringLiteral("→"));
            arrow->setStyleSheet(QStringLiteral("color:#7f6a5b;"));
            const int arrowColumn = turn ? column : column + (returning ? 1 : -1);
            chipLayout_->addWidget(arrow, turn ? 1 : row, arrowColumn,
                                   Qt::AlignCenter);
        }
        chipLayout_->addWidget(makeChip(order[index], index + 1),
                               row, column, Qt::AlignCenter);
    }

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
    for (const auto& entry : badges_) {
        delete entry.second;
    }
    badges_.clear();
}

void SortingPage::rebuildShapeSelectors(const std::vector<int>& tubes) {
    clearShapeSelectors();

    for (int tube : tubes) {
        auto* badge = new QPushButton(board_);
        badge->setObjectName(QString("shapeBadge%1").arg(tube));
        badge->setStyleSheet("QPushButton {background:#171831;border:1px solid #cb985e;border-radius:8px;padding:0;} QPushButton:hover {border-color:#ffdf94;}");
        badge->setCursor(Qt::PointingHandCursor);
        connect(badge, &QPushButton::clicked, this, [this,tube] { openPalette(tube); });
        badges_[tube] = badge;
    }
    refreshBadges();
}

namespace {
class ChoiceButton : public QPushButton {
public:
    using QPushButton::QPushButton;
    std::function<void()> preview;
    void enterEvent(QEnterEvent* event) override {
        QPushButton::enterEvent(event);
        preview();
    }
};

QIcon thumbnail(const FireworkShot& shot) {
    QPixmap image(120, 100);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    auto geometry = burstGeometry(shot, image.size(), false, .40);
    const auto targets = buildTargets(shot, geometry);
    paintBurst(painter, geometry, shot, targets, shot.lettering() ? shot.progress(1175) : .48);
    if (!shot.lettering()) {
        painter.setPen(QPen(ballColor(shot.color).lighter(135), 5, Qt::SolidLine, Qt::RoundCap));
        painter.drawPoints(targets.points);
    }
    return QIcon(image);
}
}

void SortingPage::refreshBadges() {
    for (auto [tube, badge] : badges_) {
        auto shape = session_->tubeShape(tube);
        if (shape == FireworkShape::Default) shape = loadout_.defaultShape();
        FireworkShot shot{session_->tubes()[tube].front(), shape, {}};
        if (shot.lettering()) {
            shot.text = QString::fromStdString(session_->tubeText(tube));
        }
        badge->setIcon(thumbnail(shot));
        badge->setIconSize(QSize(40,32));
        badge->setToolTip(shapeName(shape) + " " + shot.text);
        badge->setProperty("shape", int(shape));
    }
}

void SortingPage::openPalette(int tube) {
    auto* badge = badges_.at(tube);
    auto* panel = new QFrame(badge, Qt::Popup);
    panel->setAttribute(Qt::WA_DeleteOnClose);
    panel->setObjectName("shapePalette");
    panel->setStyleSheet("QFrame#shapePalette {background:#231c29;border:1px solid #bb9563;} QPushButton:checked {border:2px solid #ffcb79;}");
    auto* layout = new QVBoxLayout(panel);
    auto* preview = new FireworksWidget(panel);
    preview->setMinimumSize(340,165);
    layout->addWidget(preview);
    auto* all = new QCheckBox("全部应用", panel);
    all->setObjectName("applyAll");
    auto* grid = new QGridLayout;
    layout->addLayout(grid);

    const Color tubeColor = session_->tubes()[tube].front();
    struct PaletteState {
        FireworkShape applied = FireworkShape::Default;
        FireworkShape browsingText = FireworkShape::Default;
        QString currentText;
        std::map<int, QPushButton*> styleButtons;
    };
    auto state = std::make_shared<PaletteState>();
    state->applied = session_->tubeShape(tube);
    if (state->applied == FireworkShape::Default) {
        state->applied = loadout_.defaultShape();
    }
    state->currentText = QString::fromStdString(session_->tubeText(tube));
    state->browsingText =
        isTextShape(state->applied) ? state->applied : FireworkShape::Default;

    std::vector<FireworkShape> choices{FireworkShape::Circle};
    if (loadout_.starOwned) choices.push_back(FireworkShape::Star);
    if (loadout_.sakura) choices.push_back(FireworkShape::Sakura);
    const auto addTextChoice = [&](FireworkShape shape, bool owned) {
        if (owned) {
            choices.push_back(shape);
        }
    };
    if (loadout_.letter && loadout_.letterFirst)
        addTextChoice(FireworkShape::Letter, loadout_.letter);
    addTextChoice(FireworkShape::Text, loadout_.textOwned);
    if (loadout_.letter && !loadout_.letterFirst)
        addTextChoice(FireworkShape::Letter, loadout_.letter);

    const auto styleId = [](FireworkShape shape) -> const char* {
        return shape == FireworkShape::Letter ? kLetterItemId : kTextItemId;
    };
    const auto makeShot = [tubeColor](FireworkShape shape, const QString& text) {
        FireworkShot shot{tubeColor, shape, {}};
        if (shot.lettering()) shot.text = text;
        return shot;
    };

    std::vector<FireworkShape> randomChoices;
    for (FireworkShape shape : choices) {
        if (isTextShape(shape) && loadout_.phrasesFor(styleId(shape)).empty()) {
            continue;
        }
        randomChoices.push_back(shape);
    }

    auto apply = [this, panel, all, tube, randomChoices,
                  styleId](FireworkShape shape, const std::string& phrase,
                           bool shuffle) {
        for (int target : configTubes_) {
            if (shuffle) {
                FireworkShape pick =
                    randomChoices[QRandomGenerator::global()->bounded(
                        int(randomChoices.size()))];
                std::string pickPhrase;
                if (isTextShape(pick)) {
                    const auto& phrases = loadout_.phrasesFor(styleId(pick));
                    if (phrases.empty()) {
                        pick = FireworkShape::Circle;
                    } else {
                        pickPhrase = phrases[QRandomGenerator::global()->bounded(
                            int(phrases.size()))];
                    }
                }
                session_->setTubeShape(target, pick, pickPhrase);
            } else if (all->isChecked() || target == tube) {
                session_->setTubeShape(target, shape, phrase);
            }
        }
        panel->close();
        refreshBadges();
        emit runChanged();
    };

    auto* phraseScroll = new QScrollArea(panel);
    phraseScroll->setObjectName("phraseScroll");
    phraseScroll->setWidgetResizable(true);
    phraseScroll->setFrameShape(QFrame::NoFrame);
    phraseScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    phraseScroll->setMaximumHeight(150);
    phraseScroll->setStyleSheet(
        QStringLiteral("QScrollArea { background: transparent; border: none; } "
                       "QScrollArea > QWidget > QWidget { background: transparent; }"));
    auto* phraseContent = new QWidget();
    auto* phraseLayout = new QVBoxLayout(phraseContent);
    phraseLayout->setContentsMargins(0, 0, 0, 0);
    phraseLayout->setSpacing(4);
    phraseScroll->setWidget(phraseContent);
    phraseScroll->hide();
    layout->addWidget(phraseScroll);

    auto placePanel = [panel, badge]() {
        panel->adjustSize();
        QWidget* host = badge->window();
        auto pos = host->mapFromGlobal(
            badge->mapToGlobal(QPoint(0, badge->height())));
        pos.setX(std::clamp(pos.x(), 0,
                            std::max(0, host->width() - panel->width())));
        pos.setY(std::clamp(pos.y(), 0,
                            std::max(0, host->height() - panel->height())));
        panel->move(host->mapToGlobal(pos));
    };

    const auto updateStyleChecks = [state](FireworkShape active) {
        for (auto& entry : state->styleButtons) {
            entry.second->setChecked(entry.first == int(active));
        }
    };

    std::function<void(FireworkShape)> rebuildPhrases;
    rebuildPhrases = [this, state, apply, panel, preview, phraseScroll,
                      phraseLayout, placePanel, styleId, makeShot](
                         FireworkShape style) {
        while (QLayoutItem* item = phraseLayout->takeAt(0)) {
            delete item->widget();
            delete item;
        }
        const auto& phrases = loadout_.phrasesFor(styleId(style));
        if (phrases.empty()) {
            auto* empty = new QLabel(QStringLiteral("尚未收藏短句"));
            empty->setStyleSheet(QStringLiteral("color:#b9a08d; font-size:12px;"));
            phraseLayout->addWidget(empty);
            phraseScroll->show();
            placePanel();
            return;
        }
        const QString appliedPhrase =
            style == state->applied ? state->currentText : QString();
        for (int index = 0; index < static_cast<int>(phrases.size()); ++index) {
            const QString phrase = QString::fromStdString(phrases[static_cast<std::size_t>(index)]);
            const FireworkShot shot = makeShot(style, phrase);
            auto* button = new ChoiceButton(phrase);
            button->setObjectName(QString("phraseButton%1").arg(index));
            button->setIcon(thumbnail(shot));
            button->setIconSize(QSize(34, 28));
            button->setCheckable(true);
            button->setChecked(style == state->applied &&
                               phrase == appliedPhrase);
            button->preview = [preview, shot] {
                preview->playSingle(shot.color, shot.shape, shot.text);
            };
            connect(button, &QPushButton::clicked, panel,
                    [apply, style, phrase] {
                        apply(style, phrase.toStdString(), false);
                    });
            phraseLayout->addWidget(button);
        }
        phraseScroll->show();
        placePanel();
    };

    int index = 0;
    for (auto shape : choices) {
        const bool text = isTextShape(shape);
        QString previewPhrase;
        if (text) {
            const auto& phrases = loadout_.phrasesFor(styleId(shape));
            if (!phrases.empty()) {
                previewPhrase = QString::fromStdString(phrases.front());
                if (shape == state->applied && !state->currentText.isEmpty() &&
                    std::find(phrases.begin(), phrases.end(),
                              state->currentText.toStdString()) != phrases.end()) {
                    previewPhrase = state->currentText;
                }
            }
        }
        const FireworkShot shot = makeShot(shape, previewPhrase);
        auto* button = new ChoiceButton(
            shapeName(shape) + (text ? " · " + previewPhrase : QString()));
        button->setObjectName(QString("choice%1").arg(int(shape)));
        button->setIcon(thumbnail(shot));
        button->setIconSize(QSize(38,32));
        button->setCheckable(true);
        button->setChecked(state->applied == shape);
        button->preview = [preview, shot] {
            preview->playSingle(shot.color, shot.shape, shot.text);
        };
        connect(button, &QPushButton::clicked, panel,
                [state, updateStyleChecks, rebuildPhrases, apply, preview,
                 shape, text, previewPhrase, tubeColor] {
                    if (!text) {
                        apply(shape, std::string(), false);
                        return;
                    }
                    state->browsingText = shape;
                    updateStyleChecks(shape);
                    rebuildPhrases(shape);
                    preview->playSingle(tubeColor, shape, previewPhrase);
                });
        state->styleButtons[int(shape)] = button;
        grid->addWidget(button,index/2,index%2);
        ++index;
    }
    preview->showStatic(
        ShowArrangement{{makeShot(state->applied, state->currentText)}});
    if (isTextShape(state->browsingText)) {
        rebuildPhrases(state->browsingText);
    }
    auto* actions = new QHBoxLayout;
    layout->addLayout(actions);
    auto* follow = new QPushButton("跟随默认");
    follow->setObjectName("followDefault");
    actions->addWidget(follow);
    connect(follow, &QPushButton::clicked, panel,
            [apply] { apply(FireworkShape::Default, std::string(), false); });
    if (session_->canDeliver()) {
        actions->addWidget(all);
        auto* random = new QPushButton("随机搭配");
        random->setObjectName("shuffle");
        actions->addWidget(random);
        connect(random, &QPushButton::clicked, panel,
                [apply] { apply(FireworkShape::Circle, std::string(), true); });
    } else all->hide();
    auto* cancel = new QPushButton("取消");
    cancel->setObjectName("paletteCancelButton");
    actions->addWidget(cancel);
    connect(cancel, &QPushButton::clicked, panel, &QWidget::close);
    connect(new QShortcut(QKeySequence(Qt::Key_Escape), panel), &QShortcut::activated,
            panel, &QWidget::close);
    placePanel();
    panel->show();
}

void SortingPage::positionShapeSelectors() {
    for (const auto& [tube, combo] : badges_) {
        const QRect bounds = board_->shapeSelectorRect(tube);
        if (!bounds.isEmpty()) {
            combo->setGeometry(bounds);
        }
        combo->setEnabled(!session_->delivered());
        combo->setVisible(!bounds.isEmpty());
    }
}

void SortingPage::refreshButtons() {
    undoButton_->setEnabled(session_->canUndo());
    restartButton_->setEnabled(!session_->delivered());
    abandonButton_->setEnabled(!session_->delivered());
    deliverButton_->setEnabled(session_->canDeliver());

    if (session_->delivered()) {
        deliverButton_->setText(QStringLiteral("交货已登记"));
        return;
    }
    const auto result = session_->deliveryResult();
    if (!result) {
        deliverButton_->setText(QStringLiteral("交货"));
        return;
    }
    deliverButton_->setText(QStringLiteral("交货 · 获得 %1").arg(money(result->total())));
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
    if (badges_.count(index)) {
        openPalette(index);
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
