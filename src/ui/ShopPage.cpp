#include <QTabBar>
#include "ui/ShopPage.h"

#include "ui/FireworksWidget.h"
#include "ui/FireworksPainter.h"
#include "ui/Theme.h"

#include <QFrame>
#include <QGridLayout>
#include <QHideEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QStringList>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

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

QString sceneEffect(const std::string& id) {
    if (id == kLanternItemId) return sceneEffect(kLampItemId);
    if (id == kWorkshopItemId) return sceneEffect(kWoodItemId);
    if (id == kPaperItemId) return sceneEffect(kWrapperItemId);
    if (id == kSakuraItemId) return sceneEffect(kStarItemId);
    if (id == kFestivalItemId) return sceneEffect(kLakeItemId);
    if (id == kLetterItemId) return sceneEffect(kTextItemId);
    if (id == kLampItemId) {
        return QStringLiteral("分拣盘面");
    }
    if (id == kWoodItemId) {
        return QStringLiteral("工作台桌面");
    }
    if (id == kStarItemId) {
        return QStringLiteral("默认绽放");
    }
    if (id == kTextItemId) {
        return QStringLiteral("逐筒编排");
    }
    if (id == kWrapperItemId) {
        return QStringLiteral("成品包装");
    }
    if (id == kLakeItemId) {
        return QStringLiteral("燃放场地");
    }
    return QString();
}

void paintWoodPreview(QPainter& painter, const QRectF& rect) {
    QLinearGradient board(rect.topLeft(), rect.bottomLeft());
    board.setColorAt(0.0, QColor(0x4A, 0x2E, 0x1D));
    board.setColorAt(0.5, QColor(0x35, 0x1F, 0x14));
    board.setColorAt(1.0, QColor(0x24, 0x14, 0x0D));
    painter.setPen(QPen(QColor(0x7A, 0x4C, 0x2E), 1.2));
    painter.setBrush(board);
    painter.drawRoundedRect(rect, 12, 12);
    for (int line = 0; line < 11; ++line) {
        const qreal baseY = rect.top() + rect.height() * (line + 0.5) / 11.0;
        QPainterPath path;
        path.moveTo(rect.left() + 8.0, baseY);
        for (int segment = 1; segment <= 12; ++segment) {
            const qreal x = rect.left() + 8.0 + (rect.width() - 16.0) * segment / 12;
            path.lineTo(x, baseY + std::sin(segment * 0.9 + line * 1.7) * 1.6);
        }
        painter.setPen(QPen(QColor(0x9A, 0x63, 0x39, 26 + (line % 4) * 7), 1.1));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
    }
}

void paintWrapperPreview(QPainter& painter, const QRectF& rect) {
    painter.setPen(QPen(QColor(0x3D, 0x2A, 0x22), 1.0));
    painter.setBrush(QColor(0x1B, 0x12, 0x0F));
    painter.drawRoundedRect(rect, 12, 12);

    const qreal bodyWidth = std::min<qreal>(rect.width() * 0.30, rect.height() * 0.42);
    const qreal bodyHeight = rect.height() * 0.62;
    const QRectF body(rect.center().x() - bodyWidth / 2.0,
                      rect.center().y() - bodyHeight / 2.0 + 4.0, bodyWidth,
                      bodyHeight);

    painter.setPen(QPen(QColor(0xC7, 0x99, 0x66), bodyWidth * 0.09, Qt::SolidLine,
                       Qt::RoundCap));
    painter.drawLine(QPointF(body.center().x(), body.bottom() - 2.0),
                     QPointF(body.center().x(), body.bottom() + rect.height() * 0.16));

    QLinearGradient wrapper(body.topLeft(), body.topRight());
    wrapper.setColorAt(0.0, QColor(0x6E, 0x13, 0x10));
    wrapper.setColorAt(0.28, QColor(0xB8, 0x2A, 0x1F));
    wrapper.setColorAt(0.58, QColor(0xE8, 0xB4, 0x4C));
    wrapper.setColorAt(0.82, QColor(0xB8, 0x2A, 0x1F));
    wrapper.setColorAt(1.0, QColor(0x6E, 0x13, 0x10));
    painter.setPen(QPen(QColor(0xFF, 0xD9, 0x8A), 1.3));
    painter.setBrush(wrapper);
    painter.drawRoundedRect(body, 5, 5);

    const QRectF band(body.left(), body.top() + body.height() * 0.34, body.width(),
                      body.height() * 0.30);
    QLinearGradient colorBand(band.topLeft(), band.bottomLeft());
    const QColor main = ballColor(Color::Blue);
    colorBand.setColorAt(0.0, main.lighter(135));
    colorBand.setColorAt(0.55, main);
    colorBand.setColorAt(1.0, main.darker(125));
    painter.setPen(QPen(QColor(0xFF, 0xE6, 0xA8), 1.0));
    painter.setBrush(colorBand);
    painter.drawRect(band);

    QPainterPath cap;
    cap.moveTo(body.left() - bodyWidth * 0.10, body.top());
    cap.lineTo(body.center().x(), body.top() - bodyWidth * 0.52);
    cap.lineTo(body.right() + bodyWidth * 0.10, body.top());
    cap.closeSubpath();
    painter.setPen(QPen(QColor(0xFF, 0xE6, 0xA8), 1.0));
    painter.setBrush(QColor(0xF2, 0xC1, 0x62));
    painter.drawPath(cap);
}

class LampPreviewWidget : public QWidget {
public:
    explicit LampPreviewWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(120);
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
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
        const qreal signWidth = std::min<qreal>(width() - 26.0, 300.0);
        const qreal signHeight = std::min<qreal>(height() - 26.0, 78.0);
        paintLampSign(painter,
                      QRectF((width() - signWidth) / 2.0,
                             (height() - signHeight) / 2.0, signWidth, signHeight),
                      true);
    }
};

class WoodPreviewWidget : public QWidget {
public:
    explicit WoodPreviewWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(120);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        paintWoodPreview(painter,
                         QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5));
    }
};

class WrapperPreviewWidget : public QWidget {
public:
    explicit WrapperPreviewWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(120);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        paintWrapperPreview(painter,
                            QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5));
    }
};

FireworksWidget* makeBurstPreview(QWidget* parent, const char* objectName,
                                  FireworkShape shape, Color color,
                                  const QString& text, bool lakeside) {
    auto* preview = new FireworksWidget(parent);
    preview->setObjectName(QString::fromLatin1(objectName));
    preview->setMinimumWidth(160);
    preview->setMinimumHeight(118);
    preview->setRadiusFraction(0.36);
    ShowArrangement arrangement;
    arrangement.lakeside = lakeside;
    FireworkShot shot;
    shot.color = color;
    shot.shape = shape;
    shot.text = text;
    shot.x = 0.5;
    shot.y = lakeside ? 0.36 : 0.46;
    arrangement.shots.push_back(shot);
    preview->showStatic(arrangement);
    return preview;
}

}  // namespace

ShopPage::ShopPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("shopPage"));
    messageTimer_ = new QTimer(this);
    messageTimer_->setSingleShot(true);
    messageTimer_->setInterval(3000);
    messageTimer_->setTimerType(Qt::PreciseTimer);
    connect(messageTimer_, &QTimer::timeout, this, &ShopPage::clearOrdinaryMessage);
    buildUi();
    refresh();
}

void ShopPage::buildUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 20, 28, 20);
    root->setSpacing(10);

    auto* header = new QHBoxLayout();
    header->setSpacing(12);
    auto* back = new QPushButton(QStringLiteral("←  返回"));
    back->setObjectName(QStringLiteral("shopBackButton"));
    back->setCursor(Qt::PointingHandCursor);
    connect(back, &QPushButton::clicked, this, &ShopPage::backRequested);
    header->addWidget(back, 0, Qt::AlignVCenter);

    auto* title = makeLabel(QStringLiteral("外观商店"), "pageTitle");
    title->setObjectName(QStringLiteral("shopTitle"));
    header->addWidget(title);
    auto* tabs = new QTabBar;
    tabs->setObjectName("shopCategories");
    tabs->setDrawBase(false);
    tabs->setStyleSheet(
        QStringLiteral("QTabBar { background:#211613; } "
                       "QTabBar::tab { padding:8px 10px; color:#ebcda2; "
                       "background-color:#2b1d18; border:1px solid #4a3328; "
                       "border-radius:8px; margin-right:4px; } "
                       "QTabBar::tab:hover { background-color:#3a261e; "
                       "color:#ffda87; border-color:#6c4b39; } "
                       "QTabBar::tab:selected { background-color:#4a2e1d; "
                       "color:#ffda87; border-bottom:2px solid #ffba68; }"));
    for (auto label : {"灯饰","工作台","筒纸","形状","场景","文字"})
        tabs->addTab(QString::fromUtf8(label));
    header->addWidget(tabs, 1);

    auto* balanceBox = new QFrame();
    balanceBox->setObjectName(QStringLiteral("card"));
    auto* balanceLayout = new QVBoxLayout(balanceBox);
    balanceLayout->setContentsMargins(16, 7, 16, 7);
    balanceLayout->setSpacing(0);
    balanceLayout->addWidget(makeLabel(QStringLiteral("当前余额"), "caption"));
    balanceLabel_ = makeLabel(QStringLiteral("¥0"), "shopBalanceLabel");
    balanceLabel_->setStyleSheet(
        QStringLiteral("color:#f3b35b; font-size:21px; font-weight:700;"));
    balanceLayout->addWidget(balanceLabel_);
    header->addWidget(balanceBox, 0, Qt::AlignVCenter);
    root->addLayout(header);

    notice_ = new QFrame(this);
    auto* noticeLayout = new QVBoxLayout(notice_);
    noticeLayout->setContentsMargins(0, 0, 0, 0);
    noticeLayout->setSpacing(8);
    retryRow_ = new QWidget(notice_);
    auto* retryLayout = new QHBoxLayout(retryRow_);
    retryLayout->setContentsMargins(0, 0, 0, 0);
    retryLayout->setSpacing(8);
    saveErrorLabel_ = makeLabel(QString(), "shopSaveError");
    saveErrorLabel_->setWordWrap(true);
    retryLayout->addWidget(saveErrorLabel_, 1);
    retryButton_ = new QPushButton(QStringLiteral("重试保存"));
    retryButton_->setObjectName(QStringLiteral("shopRetryButton"));
    retryButton_->setCursor(Qt::PointingHandCursor);
    connect(retryButton_, &QPushButton::clicked, this, &ShopPage::retrySaveRequested);
    retryLayout->addWidget(retryButton_, 0, Qt::AlignVCenter);
    noticeLayout->addWidget(retryRow_);
    retryRow_->hide();
    messageLabel_ = makeLabel(QString(), "shopMessage");
    messageLabel_->setWordWrap(true);
    noticeLayout->addWidget(messageLabel_);
    messageLabel_->hide();
    notice_->hide();

    auto* scroll = new QScrollArea();
    scroll->setObjectName(QStringLiteral("shopScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet(
        QStringLiteral("QScrollArea { background: transparent; border: none; } "
                       "QScrollArea > QWidget > QWidget { background: transparent; }"));
    auto* content = new QWidget();
    auto* grid = new QGridLayout(content);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(12);

    auto& lamp = addCard(
        kLampItemId, QStringLiteral("工作台灯牌"),
        new LampPreviewWidget(), QStringLiteral("Lamp"), QString(), false);
    lamp.status->setObjectName(QStringLiteral("lampStatusLabel"));
    if (lamp.price != nullptr) {
        lamp.price->setObjectName(QStringLiteral("lampPriceLabel"));
    }

    auto& wood = addCard(
        kWoodItemId, QStringLiteral("木纹工作台"),
        new WoodPreviewWidget(), QStringLiteral("Wood"), QString(), false);

    auto& star = addCard(
        kStarItemId, QStringLiteral("星形烟花"),
        makeBurstPreview(this, "starPreviewWidget", FireworkShape::Star,
                         Color::Yellow, QString(), false),
        QStringLiteral("Star"), QStringLiteral("previewStarButton"), false);

    auto& text = addCard(
        kTextItemId, QStringLiteral("定制文字烟花"),
        makeBurstPreview(this, "textPreviewWidget", FireworkShape::Text,
                         Color::Red, QStringLiteral("新年"), false),
        QStringLiteral("Text"), QStringLiteral("previewTextButton"), true);
    FireworksWidget* starPreview = star.burstPreview;
    connect(starPreview, &FireworksWidget::sequenceFinished, starPreview,
            [starPreview, sample = starPreview->arrangement()]() {
                starPreview->showStatic(sample);
            });
    connect(text.burstPreview, &FireworksWidget::sequenceFinished, this,
            &ShopPage::updateTextPreview);

    auto& wrapper = addCard(
        kWrapperItemId, QStringLiteral("红金筒纸"),
        new WrapperPreviewWidget(), QStringLiteral("Wrapper"), QString(), false);

    auto& lake = addCard(
        kLakeItemId, QStringLiteral("湖畔倒影"),
        makeBurstPreview(this, "lakePreviewWidget", FireworkShape::Circle,
                         Color::Green, QString(), true),
        QStringLiteral("Lake"), QString(), false);

    auto art = [](QString name) {
        auto* label = new QLabel;
        label->setAlignment(Qt::AlignCenter);
        label->setPixmap(QPixmap(":/assets/" + name + ".png").scaled(320, 158, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        return label;
    };
    addCard(kLanternItemId, "夏祭提灯", art("lantern"), "Lantern", {}, false);
    addCard(kWorkshopItemId, "夏夜工坊", art("workshop"), "Workshop", {}, false);
    addCard(kPaperItemId, "樱花和纸", art("paper"), "Paper", {}, false);
    auto* sakura = makeBurstPreview(this, "sakuraPreview", FireworkShape::Sakura, Color::Red, {}, false);
    addCard(kSakuraItemId, "樱花烟花", sakura, "Sakura", "previewSakuraButton", false);
    connect(sakura, &FireworksWidget::sequenceFinished, sakura,
            [sakura, sample = sakura->arrangement()] { sakura->showStatic(sample); });
    auto* festival = makeBurstPreview(this, "festivalPreview", FireworkShape::Sakura, Color::Yellow, {}, false);
    auto scene = festival->arrangement();
    scene.festival = true;
    festival->showStatic(scene);
    addCard(kFestivalItemId, "夏祭之夜", festival, "Festival", {}, false);
    auto* letter = makeBurstPreview(this, "letterPreview", FireworkShape::Letter, Color::Red, "花火", false);
    addCard(kLetterItemId, "花笺寄语", letter, "Letter", "previewLetterButton", true);
    connect(letter, &FireworksWidget::sequenceFinished, this, &ShopPage::updateTextPreview);

    int column = 0;
    for (const auto& item : shopItems())
        grid->addWidget(cards_.at(item.id).buy->parentWidget(), 0, column++ % 2);
    auto select = [this](int category) {
        resetPendingTextPurchase();
        for (const auto& item : shopItems())
            cards_.at(item.id).buy->parentWidget()->setVisible(int(item.category) == category);
    };
    connect(tabs, &QTabBar::currentChanged, this, select);
    select(0);
    scroll->setWidget(content);
    root->addWidget(scroll, 1);
}

ShopPage::CardState& ShopPage::addCard(const std::string& id, const QString& title,
                                       QWidget* preview, const QString& suffix,
                                       const QString& trialObjectName, bool textCard) {
    auto* card = new QFrame();
    card->setObjectName(QStringLiteral("card"));
    card->setMinimumHeight(286);
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(6);

    auto* topRow = new QHBoxLayout();
    topRow->setSpacing(6);
    auto* titleLabel = makeLabel(title, "cardTitle");
    titleLabel->setStyleSheet(QStringLiteral("font-size:15px; font-weight:700;"));
    topRow->addWidget(titleLabel);
    auto* sceneBadge = makeLabel(sceneEffect(id), "sceneBadge");
    sceneBadge->setStyleSheet(
        QStringLiteral("color:#d99a55; background:#2b1d18; border:1px solid #4a3328; "
                       "border-radius:7px; padding:1px 6px; font-size:10px;"));
    topRow->addWidget(sceneBadge, 0, Qt::AlignVCenter);
    topRow->addStretch(1);
    auto* status = makeLabel(QString());
    status->setObjectName(
        QStringLiteral("%1StatusLabel").arg(suffix.toLower()));
    status->setProperty("badge", "pending");
    topRow->addWidget(status, 0, Qt::AlignVCenter);
    layout->addLayout(topRow);

    preview->setParent(card);
    layout->addWidget(preview, 1);

    CardState state;
    state.id = id;
    state.status = status;

    if (textCard) {
        auto* editRow = new QHBoxLayout();
        editRow->setSpacing(6);
        state.textEdit = new QLineEdit();
        state.textEdit->setObjectName(id == kLetterItemId ? "letterTextEdit" : "customTextEdit");
        state.textEdit->setPlaceholderText(QStringLiteral("1–6 字"));
        state.textEdit->setMaxLength(24);
        state.textEdit->setMinimumHeight(28);
        editRow->addWidget(state.textEdit, 1);
        state.trial = new QPushButton(QStringLiteral("试放"));
        state.trial->setObjectName(trialObjectName);
        state.trial->setCursor(Qt::PointingHandCursor);
        connect(state.trial, &QPushButton::clicked, this, [this, id] { playTextTrial(id); });
        editRow->addWidget(state.trial);
        layout->addLayout(editRow);

        state.collection = makeLabel(
            QString(), id == kLetterItemId ? "letterTextsLabel" : "customTextsLabel");
        state.collection->setFixedHeight(18);
        state.collection->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        state.collection->setStyleSheet(
            QStringLiteral("color:#b9a08d; font-size:11px;"));
        layout->addWidget(state.collection);

        connect(state.textEdit, &QLineEdit::textEdited, this,
                [this, id](const QString&) {
                    if (messageSource_ == QString::fromStdString(id)) {
                        clearOrdinaryMessage();
                    }
                    updateTextPreview();
                });

        if (!textPrompt_) {
        textPrompt_ = new QFrame(this);
        textPrompt_->setObjectName(QStringLiteral("textPurchasePrompt"));
        textPrompt_->setStyleSheet(
            QStringLiteral("QFrame#textPurchasePrompt { background:#2b1d18; "
                           "border:1px solid #6b4a26; border-radius:9px; }"));
        auto* promptLayout = new QHBoxLayout(textPrompt_);
        promptLayout->setContentsMargins(8, 6, 8, 6);
        promptLayout->setSpacing(4);
        textPromptLabel_ = makeLabel(QString(), "textPurchasePromptLabel");
        textPromptLabel_->setWordWrap(true);
        textPromptLabel_->setStyleSheet(
            QStringLiteral("color:#f7d49a; font-size:10px;"));
        promptLayout->addWidget(textPromptLabel_, 1);
        textConfirmButton_ = new QPushButton(QStringLiteral("确认购买"));
        textConfirmButton_->setObjectName(QStringLiteral("confirmTextPurchaseButton"));
        textConfirmButton_->setProperty("accent", true);
        textConfirmButton_->setCursor(Qt::PointingHandCursor);
        connect(textConfirmButton_, &QPushButton::clicked, this, [this]() {
            if (pendingText_.empty()) {
                return;
            }
            const QString text = QString::fromStdString(pendingText_);
            const QString id = QString::fromStdString(pendingId_);
            pendingText_.clear();
            pendingId_.clear();
            if (textPrompt_ != nullptr) {
                textPrompt_->hide();
            }
            emit buyRequested(id, text);
        });
        promptLayout->addWidget(textConfirmButton_);
        textCancelButton_ = new QPushButton(QStringLiteral("取消"));
        textCancelButton_->setObjectName(QStringLiteral("cancelTextPurchaseButton"));
        textCancelButton_->setCursor(Qt::PointingHandCursor);
        connect(textCancelButton_, &QPushButton::clicked, this,
                &ShopPage::resetPendingTextPurchase);
        promptLayout->addWidget(textCancelButton_);
        textPrompt_->hide();
        }
    } else if (!trialObjectName.isEmpty()) {
        auto* trialRow = new QHBoxLayout();
        trialRow->addStretch(1);
        state.trial = new QPushButton(QStringLiteral("试放"));
        state.trial->setObjectName(trialObjectName);
        state.trial->setCursor(Qt::PointingHandCursor);
        connect(state.trial, &QPushButton::clicked, this, [this, id] {
            if (id == kSakuraItemId)
                cards_.at(id).burstPreview->playSingle(Color::Red, FireworkShape::Sakura);
            else playStarPreview();
        });
        trialRow->addWidget(state.trial);
        layout->addLayout(trialRow);
    }

    auto* footerRow = new QHBoxLayout();
    footerRow->setSpacing(6);
    auto* price = makeLabel(QStringLiteral("¥0"), nullptr);
    price->setObjectName(QStringLiteral("%1PriceLabel").arg(suffix.toLower()));
    price->setStyleSheet(
        QStringLiteral("color:#f3b35b; font-size:20px; font-weight:700;"));
    footerRow->addWidget(price);
    footerRow->addStretch(1);

    state.equip = new QPushButton(QStringLiteral("卸下"));
    state.equip->setObjectName(
        QStringLiteral("toggle%1Button").arg(suffix));
    state.equip->setCursor(Qt::PointingHandCursor);
    state.equip->setMinimumHeight(32);
    connect(state.equip, &QPushButton::clicked, this, [this, id]() {
        const bool equipped = isEquipped(progress_, id);
        emit equipRequested(QString::fromStdString(id), !equipped);
    });
    footerRow->addWidget(state.equip);

    state.buy = new QPushButton(QStringLiteral("购买"));
    state.buy->setObjectName(QStringLiteral("buy%1Button").arg(suffix));
    state.buy->setProperty("accent", true);
    state.buy->setCursor(Qt::PointingHandCursor);
    state.buy->setMinimumHeight(32);
    connect(state.buy, &QPushButton::clicked, this,
            [this, id]() { onBuyClicked(id); });
    footerRow->addWidget(state.buy);
    layout->addLayout(footerRow);

    state.burstPreview = qobject_cast<FireworksWidget*>(preview);
    price->setObjectName(QStringLiteral("%1PriceLabel").arg(suffix.toLower()));

    state.price = price;
    cards_[id] = state;
    return cards_[id];
}

QString ShopPage::itemName(const std::string& id) const {
    if (id == kLanternItemId) return "夏祭提灯";
    if (id == kWorkshopItemId) return "夏夜工坊";
    if (id == kPaperItemId) return "樱花和纸";
    if (id == kSakuraItemId) return "樱花烟花";
    if (id == kFestivalItemId) return "夏祭之夜";
    if (id == kLetterItemId) return "花笺寄语";
    if (id == kLampItemId) {
        return QStringLiteral("工作台灯牌");
    }
    if (id == kWoodItemId) {
        return QStringLiteral("木纹工作台");
    }
    if (id == kStarItemId) {
        return QStringLiteral("星形烟花");
    }
    if (id == kTextItemId) {
        return QStringLiteral("定制文字烟花");
    }
    if (id == kWrapperItemId) {
        return QStringLiteral("红金筒纸");
    }
    if (id == kLakeItemId) {
        return QStringLiteral("湖畔倒影");
    }
    return QStringLiteral("外观");
}

QString ShopPage::draftText(const std::string& id) const {
    const auto found = cards_.find(id);
    if (found == cards_.end() || found->second.textEdit == nullptr) {
        return QString();
    }
    return found->second.textEdit->text().trimmed();
}

QString ShopPage::previewText(const std::string& id) const {
    const QString draft = draftText(id);
    if (!draft.isEmpty()) {
        return draft;
    }
    const auto& phrases = textPhrasesFor(progress_, id);
    if (!phrases.empty()) {
        return QString::fromStdString(phrases.front());
    }
    return QString();
}

void ShopPage::updateTextPreview() {
    for (auto id : {kTextItemId, kLetterItemId}) {
    const auto found = cards_.find(id);
    if (found == cards_.end() || found->second.burstPreview == nullptr) {
        return;
    }
    QString text = previewText(id);
    if (text.isEmpty()) {
        text = QStringLiteral("新年");
    }
    ShowArrangement arrangement;
    FireworkShot shot;
    shot.color = Color::Red;
    shot.shape = id == kLetterItemId ? FireworkShape::Letter : FireworkShape::Text;
    shot.text = text.isEmpty() ? QStringLiteral("新年") : text;
    shot.x = 0.5;
    shot.y = 0.46;
    arrangement.shots.push_back(shot);
    found->second.burstPreview->showStatic(arrangement);
    }
}

void ShopPage::onBuyClicked(const std::string& id) {
    if (!isTextItem(id) && ownsItem(progress_, id)) {
        setMessage(QStringLiteral("这件外观已经拥有，不会重复扣款。"), false);
        return;
    }
    if (isTextItem(id)) {
        pendingId_ = id;
        resetPendingTextPurchase();
        const QString text = draftText(id);
        const TextValidation validation = validateCustomText(text.toStdString());
        if (validation != TextValidation::Ok || !hasDisplayableTextOutline(text)) {
            if (validation == TextValidation::Empty) {
                setMessageFor(id, QStringLiteral("请先输入 1–6 个字的短句，再购买文字烟花。"), true);
            } else if (validation == TextValidation::TooLong) {
                setMessageFor(id, QStringLiteral("短句最多 6 个字，请删减后再试。"), true);
            } else {
                setMessageFor(id, QStringLiteral("短句包含不可显示的字符，请换一句。"), true);
            }
            return;
        }
        if (ownsTextPhrase(progress_, id, text.toStdString())) {
            setMessageFor(id, QStringLiteral("这句短句已收藏，不会重复扣款。"), false);
            return;
        }
        pendingText_ = text.toStdString();
        const ShopItem* item = findShopItem(id);
        if (textPrompt_ != nullptr) {
            clearOrdinaryMessage();
            textPromptLabel_->setText(
                QStringLiteral("购买「%1」的短句「%2」？扣款 %3，收藏后可在任意订单免费选用。")
                    .arg(itemName(id), text,
                         money(item != nullptr ? item->price : 0)));
            textPrompt_->show();
            positionOverlay(textPrompt_);
            textPrompt_->raise();
        }
        return;
    }
    emit buyRequested(QString::fromStdString(id), QString());
}

void ShopPage::resetPendingTextPurchase() {
    pendingText_.clear();
    if (textPrompt_ != nullptr) {
        textPrompt_->hide();
    }
}

void ShopPage::setProgress(const ProgressState& progress) {
    progress_ = progress;
    resetPendingTextPurchase();
    refresh();
}

void ShopPage::refresh() {
    balanceLabel_->setText(money(progress_.balance));
    for (auto& entry : cards_) {
        refreshCard(entry.second);
    }
    updateTextPreview();
}

void ShopPage::refreshCard(CardState& card) {
    const ShopItem* item = findShopItem(card.id);
    if (item == nullptr) {
        return;
    }
    const bool owned = ownsItem(progress_, card.id);
    const bool equipped = isEquipped(progress_, card.id);
    const bool canAfford = progress_.balance >= item->price;
    const bool textItem = isTextItem(card.id);

    card.price->setText(money(item->price));
    card.buy->setVisible(textItem || !owned);
    card.buy->setEnabled(textItem || !owned);
    card.status->setVisible(owned || !canAfford);
    if (owned) {
        card.status->setText(equipped ? QStringLiteral("已装备") : QStringLiteral("已卸下"));
        card.status->setProperty("badge", equipped ? "success" : "locked");
    } else if (!canAfford) {
        card.status->setText(
            QStringLiteral("余额不足 · 差 %1")
                .arg(money(item->price - progress_.balance)));
        card.status->setProperty("badge", "warning");
    }
    repolish(card.status);

    card.equip->setVisible(owned);
    card.equip->setText(equipped ? QStringLiteral("卸下") : QStringLiteral("装备"));

    if (card.textEdit != nullptr) {
        card.textEdit->setEnabled(true);
        card.textEdit->setToolTip(QString());
        refreshCollectionLabel(card);
    }

    if (card.burstPreview != nullptr && owned && card.id == kTextItemId) {
        updateTextPreview();
    }
}

void ShopPage::setMessage(const QString& text, bool error) {
    setMessageFor({}, text, error);
}

void ShopPage::setMessageFor(const std::string& sourceId, const QString& text,
                             bool error) {
    resetPendingTextPurchase();
    if (text.isEmpty()) {
        clearOrdinaryMessage();
        return;
    }
    messageSource_ = QString::fromStdString(sourceId);
    messageLabel_->setProperty("error", error);
    repolish(messageLabel_);
    messageLabel_->setText(text);
    messageLabel_->show();
    notice_->show();
    positionOverlay(notice_);
    notice_->raise();
    messageTimer_->start();
}

void ShopPage::clearOrdinaryMessage() {
    messageTimer_->stop();
    messageSource_.clear();
    messageLabel_->hide();
    messageLabel_->clear();
    if (retryRow_->isHidden()) {
        notice_->hide();
    } else {
        positionOverlay(notice_);
    }
}

void ShopPage::refreshCollectionLabel(CardState& card) {
    if (card.collection == nullptr) {
        return;
    }
    const auto& phrases = textPhrasesFor(progress_, card.id);
    if (phrases.empty()) {
        card.collection->setText(QStringLiteral("尚未收藏短句"));
        return;
    }
    QStringList values;
    for (const std::string& phrase : phrases) {
        values.append(QString::fromStdString(phrase));
    }
    card.collection->setText(
        QStringLiteral("已收藏：%1").arg(values.join(QStringLiteral("、"))));
}

void ShopPage::showSaveError(const QString& error) {
    setSaveError(
        QStringLiteral("购买未保存：%1\n余额尚未扣除，请点击“重试保存”完成购买。")
            .arg(error));
}

void ShopPage::showEquipSaveError(const QString& error) {
    setSaveError(
        QStringLiteral("换装未保存：%1\n请点击“重试保存”完成这次装备变化。")
            .arg(error));
}

void ShopPage::setSaveError(const QString& text) {
    resetPendingTextPurchase();
    clearOrdinaryMessage();
    saveErrorLabel_->setText(text);
    retryRow_->show();
    notice_->show();
    positionOverlay(notice_);
    notice_->raise();
}

void ShopPage::clearSaveError() {
    retryRow_->hide();
    saveErrorLabel_->clear();
    clearOrdinaryMessage();
}

void ShopPage::positionOverlay(QFrame* panel) {
    if (panel == nullptr || panel->isHidden()) {
        return;
    }
    const int panelWidth = std::clamp(width() - 440, 300, 560);
    const int panelHeight = std::max(panel->sizeHint().height(),
                                     panel->layout()->totalHeightForWidth(panelWidth));
    panel->setGeometry((width() - panelWidth) / 2, 20, panelWidth, panelHeight);
}

void ShopPage::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    positionOverlay(notice_);
    positionOverlay(textPrompt_);
}

void ShopPage::playStarPreview() {
    const auto found = cards_.find(kStarItemId);
    if (found == cards_.end() || found->second.burstPreview == nullptr) {
        return;
    }
    found->second.burstPreview->playSingle(Color::Yellow, FireworkShape::Star);
}

void ShopPage::playTextTrial(const std::string& id) {
    const QString text = previewText(id);
    if (text.isEmpty()) {
        setMessageFor(id, QStringLiteral("先输入 1–6 个字的短句，再试放文字烟花。"), true);
        return;
    }
    if (validateCustomText(text.toStdString()) != TextValidation::Ok ||
        !hasDisplayableTextOutline(text)) {
        setMessageFor(id, QStringLiteral("这句文字暂时不能燃放，请改成 1–6 个可显示的字。"), true);
        return;
    }
    playTextPreview(id, text);
}

void ShopPage::playTextPreview(const std::string& id, const QString& text) {
    const auto found = cards_.find(id);
    if (found == cards_.end() || found->second.burstPreview == nullptr) {
        return;
    }
    const FireworkShape shape =
        id == kLetterItemId ? FireworkShape::Letter : FireworkShape::Text;
    found->second.burstPreview->playSingle(Color::Red, shape, text);
}

void ShopPage::hideEvent(QHideEvent* event) {
    for (auto& entry : cards_) {
        if (entry.second.burstPreview != nullptr) {
            auto* preview = entry.second.burstPreview;
            preview->showStatic(preview->arrangement());
        }
    }
    clearOrdinaryMessage();
    resetPendingTextPurchase();
    QWidget::hideEvent(event);
}

}  // namespace ui
