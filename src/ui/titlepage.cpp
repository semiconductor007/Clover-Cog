#include "titlepage.h"

#include <QCursor>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QtMath>
#include <algorithm>

namespace {
constexpr int SceneWidth = 384;
constexpr int SceneHeight = 240;
constexpr int ButtonWidth = 110;
constexpr int ButtonHeight = 24;
constexpr int ButtonX = (SceneWidth - ButtonWidth) / 2;
constexpr std::array<int, 3> ButtonY{96, 124, 152};

QCursor paw(const QString &resource, int hotspotY) {
    const QPixmap sprite(resource);
    if (sprite.isNull()) return Qt::PointingHandCursor;
    return QCursor(sprite.scaled(32, 32, Qt::IgnoreAspectRatio, Qt::FastTransformation), 14, hotspotY);
}
}

class TitlePage::Button final : public QPushButton {
public:
    Button(const QString &text, const QPixmap &atlas, int row, QWidget *parent)
        : QPushButton(text, parent), m_atlas(atlas), m_row(row) {
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);
        setAttribute(Qt::WA_MacShowFocusRect, false);
        setStyleSheet(QStringLiteral("background: transparent; border: none; padding: 0;"));
    }

    void place(const QRectF &target) {
        const QRect hitbox = target.toAlignedRect();
        m_art = target.translated(-hitbox.topLeft());
        setGeometry(hitbox);
    }

    void setSelected(bool selected) {
        m_selected = selected;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
        const int frame = isDown() ? 2 : (m_selected ? 1 : 0);
        painter.drawPixmap(m_art, m_atlas, QRect(frame * ButtonWidth, m_row * ButtonHeight,
                                                 ButtonWidth, ButtonHeight));
    }

private:
    QPixmap m_atlas;
    int m_row;
    QRectF m_art;
    bool m_selected = false;
};

TitlePage::TitlePage(QWidget *parent)
    : QWidget(parent), m_scene(QStringLiteral(":/home/scene.png")), m_title(QStringLiteral(":/home/title.png")),
      m_marker(QStringLiteral(":/home/focus.png")), m_notice(new QLabel(this)) {
    setObjectName(QStringLiteral("homePage"));
    setAccessibleName(QStringLiteral("四季农场主菜单"));
    const QPixmap atlas(QStringLiteral(":/home/buttons.png"));
    const QCursor normal = paw(QStringLiteral(":/ui/sprout/Catpaw Mouse icon.png"), 6);
    const QCursor holding = paw(QStringLiteral(":/ui/sprout/Catpaw holding Mouse icon.png"), 10);
    const QStringList labels{QStringLiteral("继续游戏"), QStringLiteral("读取存档"), QStringLiteral("玩法介绍")};
    const QStringList names{QStringLiteral("enterFarm"), QStringLiteral("loadFarm"), QStringLiteral("homeGuide")};
    for (int i = 0; i < int(m_buttons.size()); ++i) {
        auto *button = new Button(labels[i], atlas, i, this);
        m_buttons[i] = button;
        button->setObjectName(names[i]);
        button->setCursor(normal);
        button->installEventFilter(this);
        connect(button, &QPushButton::pressed, button, [button, holding] { button->setCursor(holding); });
        connect(button, &QPushButton::released, button, [button, normal] { button->setCursor(normal); });
    }
    setFocusProxy(m_buttons.front());
    m_buttons.front()->setSelected(true);
    m_notice->setObjectName(QStringLiteral("homeNotice"));
    m_notice->setAlignment(Qt::AlignCenter);
    m_notice->setWordWrap(true);
    m_notice->setMargin(5);
    m_notice->setStyleSheet(QStringLiteral("color: #472f24; background: #fff0c9; border: 2px solid #795b39;"));
    m_notice->hide();
    layoutScene();
}

QPushButton *TitlePage::continueButton() const { return m_buttons[0]; }
QPushButton *TitlePage::loadButton() const { return m_buttons[1]; }
QPushButton *TitlePage::guideButton() const { return m_buttons[2]; }

void TitlePage::setNotice(const QString &text) {
    m_notice->setText(text);
    m_notice->setVisible(!text.isEmpty());
    layoutScene();
    update();
}

void TitlePage::layoutScene() {
    int availableHeight = height();
    if (!m_notice->isHidden()) {
        const int margin = qBound(4, width() / 25, 24);
        const int noticeWidth = qMax(1, qMin(width() - 2 * margin, 640));
        const int noticeHeight = m_notice->heightForWidth(noticeWidth);
        m_notice->setGeometry((width() - noticeWidth) / 2, height() - noticeHeight - margin,
                              noticeWidth, noticeHeight);
        availableHeight = qMax(1, m_notice->y() - margin);
    }
    if (width() < 1 || availableHeight < 1) return;
    const qreal dpr = devicePixelRatioF();
    const qreal cover = qMax(width() / qreal(SceneWidth), availableHeight / qreal(SceneHeight));
    // Keep the title (y=35) and all buttons on screen, with enough space for their focus marker.
    const qreal safe = qMin(width() / 164.0, availableHeight / 182.0);
    const int physicalStep = qMin(qCeil(cover * dpr), qFloor(safe * dpr));
    m_scale = physicalStep > 0 ? physicalStep / dpr : qMin(safe, cover);
    m_origin = {qRound((width() - SceneWidth * m_scale) * dpr / 2) / dpr,
                qRound((availableHeight - SceneHeight * m_scale) * dpr / 2) / dpr};
    for (int i = 0; i < int(m_buttons.size()); ++i) {
        m_buttons[i]->place(QRectF(m_origin + QPointF(ButtonX, ButtonY[i]) * m_scale,
                                   QSizeF(ButtonWidth, ButtonHeight) * m_scale));
    }
}

void TitlePage::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
    // The landscape covers the whole screen even when a wide or tall window needs
    // a different scale for the title and controls to remain entirely visible.
    const qreal dpr = devicePixelRatioF();
    const qreal cover = qMax(width() / qreal(SceneWidth), height() / qreal(SceneHeight));
    const qreal sceneScale = qCeil(cover * dpr) / dpr;
    const QSizeF backdrop = QSizeF(SceneWidth, SceneHeight) * sceneScale;
    const QPointF origin(qRound((width() - backdrop.width()) * dpr / 2) / dpr,
                         qRound((height() - backdrop.height()) * dpr / 2) / dpr);
    painter.drawPixmap(QRectF(origin, backdrop), m_scene, m_scene.rect());
    painter.translate(m_origin);
    painter.scale(m_scale, m_scale);
    painter.drawPixmap(98, 30, m_title);
    painter.drawPixmap(ButtonX - m_marker.width() - 2, ButtonY[m_selected] + (ButtonHeight - m_marker.height()) / 2, m_marker);
}

void TitlePage::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    layoutScene();
}

bool TitlePage::event(QEvent *event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    if (event->type() == QEvent::DevicePixelRatioChange) layoutScene();
#endif
    return QWidget::event(event);
}

void TitlePage::select(int row) {
    if (row == m_selected) return;
    m_buttons[m_selected]->setSelected(false);
    m_selected = row;
    m_buttons[row]->setSelected(true);
    update();
}

bool TitlePage::eventFilter(QObject *watched, QEvent *event) {
    const auto it = std::find(m_buttons.cbegin(), m_buttons.cend(), watched);
    if (it == m_buttons.cend()) return QWidget::eventFilter(watched, event);
    const int row = int(it - m_buttons.cbegin());
    auto *button = *it;
    switch (event->type()) {
    case QEvent::MouseMove:
    case QEvent::MouseButtonPress:
        if (!button->hasFocus()) button->setFocus(Qt::MouseFocusReason);
        select(row);
        break;
    case QEvent::FocusIn:
        select(row);
        break;
    case QEvent::KeyPress: {
        const auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Down || key->key() == Qt::Key_Up) {
            const int step = key->key() == Qt::Key_Up ? -1 : 1;
            const int count = int(m_buttons.size());
            m_buttons[(row + step + count) % count]->setFocus(Qt::TabFocusReason);
            return true;
        }
        if (key->key() == Qt::Key_Enter || key->key() == Qt::Key_Return) {
            if (!key->isAutoRepeat()) button->setDown(true);
            return true;
        }
        break;
    }
    case QEvent::KeyRelease: {
        const auto *key = static_cast<QKeyEvent *>(event);
        if (key->key() == Qt::Key_Enter || key->key() == Qt::Key_Return) {
            if (!key->isAutoRepeat() && button->isDown()) button->click();
            return true;
        }
        break;
    }
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}
