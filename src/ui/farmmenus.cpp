#include "farmmenus.h"
#include "titlepage.h"

#include <QFrame>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {
QPushButton *button(const QString &label, const QString &name, bool primary = false) {
    auto *result = new QPushButton(label);
    result->setObjectName(name);
    result->setAutoDefault(true);
    result->setProperty("primary", primary);
    result->setCursor(Qt::PointingHandCursor);
    result->setMinimumHeight(34);
    return result;
}

QLabel *heading(const QString &text) {
    auto *label = new QLabel(text);
    label->setObjectName("menuHeading");
    label->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    return label;
}

QLabel *noticeLabel(const QString &name) {
    auto *label = new QLabel;
    label->setObjectName(name);
    label->setWordWrap(true);
    label->setProperty("notice", true);
    return label;
}

// Share the farm's actual ground pixels between the guide and the map.
QWidget *sample(const QString &title, const QString &file, const QRect &cell, bool grassBase = false) {
    const QPixmap sheet(file);
    QPixmap picture(48, 48);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    if (grassBase) {
        const QPixmap grass(QStringLiteral(":/tilesets/sprout/Grass.png"));
        painter.drawPixmap(picture.rect(), grass, QRect(16, 16, 16, 16));
    }
    painter.drawPixmap(picture.rect(), sheet, cell.isEmpty() ? sheet.rect() : cell);
    painter.end();
    auto *sample = new QWidget;
    auto *row = new QHBoxLayout(sample);
    row->setContentsMargins(0, 0, 0, 0);
    auto *art = new QLabel;
    art->setPixmap(picture);
    row->addWidget(art);
    row->addWidget(new QLabel(title));
    row->addStretch();
    return sample;
}

}

FarmMenus::FarmMenus(QWidget *parent, bool demo)
    : QStackedWidget(parent), m_home(new TitlePage), m_load(new QWidget),
      m_pause(new QWidget), m_guide(new QWidget) {
    setObjectName("farmMenus");
    setStyleSheet(QStringLiteral(
        "QStackedWidget#farmMenus { background: #304b3d; }"
        "QFrame#menuCard { background: #f3e5be; border: 2px solid #9c7d51; }"
        "QLabel { color: #3a3629; font-size: 14px; } QLabel#menuHeading { color: #294a36; font-size: 28px; font-weight: bold; }"
        "QLabel[notice=true] { color: #7e3e21; }"
        "QPushButton { background: #e6cfa2; color: #423527; border: 1px solid #93744e;"
        " border-bottom: 3px solid #866847; padding: 3px 14px; }"
        "QPushButton[primary=true] { background: #426747; color: #fff5d7; border-color: #304c36; }"
        "QPushButton:hover { background: #d5bd90; } QPushButton[primary=true]:hover { background: #507a52; }"
        "QPushButton:focus { border: 2px solid #975c26; } QPushButton:pressed { border-bottom-width: 1px; }"));
    const auto card = [this](QWidget *page, const QString &name) {
        addWidget(page);
        page->setObjectName(name);
        auto *outer = new QVBoxLayout(page);
        outer->setContentsMargins(12, 12, 12, 12);
        outer->setAlignment(Qt::AlignCenter);
        auto *frame = new QFrame;
        frame->setObjectName("menuCard");
        frame->setMaximumWidth(640);
        frame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        outer->addWidget(frame);
        auto *layout = new QVBoxLayout(frame);
        layout->setContentsMargins(17, 14, 17, 14);
        layout->setSpacing(9);
        return layout;
    };

    addWidget(m_home);
    connect(m_home->continueButton(), &QPushButton::clicked, this, [this] { emit enterRequested(false); });
    connect(m_home->guideButton(), &QPushButton::clicked, this, &FarmMenus::showGuide);
    connect(m_home->loadButton(), &QPushButton::clicked, this, [this] {
        emit inspectSaveRequested();
        setCurrentWidget(m_load);
        (m_confirmLoad->isEnabled() ? m_confirmLoad : m_loadBack)->setFocus();
    });

    auto *load = card(m_load, "loadPage");
    load->parentWidget()->setMaximumWidth(460);
    load->addWidget(heading(QStringLiteral("读取存档")));
    m_homeSaveSummary = new QLabel;
    m_homeSaveSummary->setObjectName("homeSaveSummary");
    m_homeSaveSummary->setWordWrap(true);
    load->addWidget(m_homeSaveSummary);
    m_loadNotice = noticeLabel("loadNotice");
    load->addWidget(m_loadNotice);
    m_confirmLoad = button(QStringLiteral("载入农场"), "confirmLoad", true);
    m_loadBack = button(QStringLiteral("返回"), "loadBack");
    load->addWidget(m_confirmLoad);
    load->addWidget(m_loadBack);
    connect(m_confirmLoad, &QPushButton::clicked, this, [this] { emit enterRequested(true); });
    connect(m_loadBack, &QPushButton::clicked, this, &FarmMenus::leaveLoad);

    auto *pause = card(m_pause, "pausePage");
    pause->parentWidget()->setMaximumWidth(410);
    pause->addWidget(heading(QStringLiteral("游戏暂停")));
    m_pauseNotice = noticeLabel("pauseNotice");
    pause->addWidget(m_pauseNotice);
    m_resume = button(QStringLiteral("继续游戏"), "resumeFarm", true);
    m_pauseGuide = button(QStringLiteral("玩法说明"), "pauseGuide");
    auto *leave = button(demo ? QStringLiteral("结束演示") : QStringLiteral("保存并返回首页"), "saveReturnHome");
    pause->addWidget(m_resume);
    pause->addWidget(m_pauseGuide);
    if (!demo) {
        auto *launch = button(QStringLiteral("打开演示农场"), "launchDemoFarm");
        pause->addWidget(launch);
        connect(launch, &QPushButton::clicked, this, &FarmMenus::demoRequested);
    }
    pause->addWidget(leave);
    connect(m_resume, &QPushButton::clicked, this, &FarmMenus::resumeRequested);
    connect(m_pauseGuide, &QPushButton::clicked, this, &FarmMenus::showGuide);
    connect(leave, &QPushButton::clicked, this, &FarmMenus::saveAndLeaveRequested);

    auto *guide = card(m_guide, "guidePage");
    guide->addWidget(heading(QStringLiteral("玩法说明")));
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet("QScrollArea, QWidget#guideContent { background: #f3e5be; }");
    auto *content = new QWidget;
    content->setObjectName("guideContent");
    auto *body = new QVBoxLayout(content);
    body->setContentsMargins(0, 0, 4, 0);
    auto *samples = new QHBoxLayout;
    samples->addWidget(sample(QStringLiteral("普通草地"), ":/tilesets/sprout/Grass.png", {0,0,48,48}));
    samples->addWidget(sample(QStringLiteral("耕地可种"), ":/tilesets/sprout/Tilled_Dirt_Wide_v2.png", {0,0,48,48}, true));
    samples->addWidget(sample(QStringLiteral("石路通行"), ":/tilesets/sprout/Stone_Ground_Tiles.png", {0,0,48,48}, true));
    body->addLayout(samples);
    auto *tools = new QHBoxLayout;
    const QString icons = QStringLiteral(":/tilesets/sprout/Basic_tools_and_meterials.png");
    tools->addWidget(sample(QStringLiteral("空手收获"), ":/ui/sprout/Catpaw Mouse icon.png", {}));
    tools->addWidget(sample(QStringLiteral("锄头翻土"), icons, {32,0,16,16}));
    tools->addWidget(sample(QStringLiteral("水壶浇地"), icons, {0,0,16,16}));
    body->addLayout(tools);
    auto *route = new QLabel(QStringLiteral(
        "西侧两块、东侧三块是指定田区。靠近田区，选锄头左键翻土，再换当季种子播种。浇水后土色会变深。鼠标停在种子上可查看成熟周期和播种季节。\n\n"
        "鼠标移到田里的一株作物上，可以查看生长进度和今天是否浇过水。换季时植株保留。适季浇水 1 天长 1 天，非适季浇水 2 天长 1 天。每株可施肥一次，下次满 1 个生长日时额外成长 1 天。\n\n"
        "水壶初始装满 12 份水，每成功浇一格消耗 1 份。到家门东边或东田的水井旁按 F 补满，空手或持任意工具都可以。商店可花 12 金币扩容到 24 份并补满。\n\n"
        "选斧头靠近树干，左键砍 4 下可伐倒树，再砍 2 下清除树桩，两次都能获得木材。花 18 金币强化后，分别只需 2 下和 1 下。\n\n"
        "空手点成熟作物即可收获。到收购摊按 F，选好数量后点「卖出」。木材每份 1 金币，单独出售。「出售全部农产品」只卖作物。在储物箱一格内按 F 存取物品。种子和肥料可以在商店购买。\n\n"
        "在家中床边按 F 并确认，可以休息到下一个 06:00。凌晨 02:00 仍未休息会昏倒，在自家床边醒来。午夜结算农田，凌晨休息不会重复成长。\n\n"
        "WASD 移动　·　滚轮或点击工具格选物　·　左键使用\n"
        "地块操作仅限脚下及周围八格，请先走近。操作结果会短暂显示提示。\n"
        "F 互动（距站点一格内，含斜角）　·　E / Tab 背包　·　Esc 暂停或关闭面板\n"
        "暂停页会停住时间。背包、交易和储物面板打开时照常走时。"));
    route->setWordWrap(true);
    body->addWidget(route);
    body->addStretch();
    scroll->setWidget(content);
    scroll->setMinimumHeight(155);
    guide->addWidget(scroll);
    m_back = button(QStringLiteral("返回"), "guideBack");
    guide->addWidget(m_back);
    connect(m_back, &QPushButton::clicked, this, &FarmMenus::leaveGuide);
}

void FarmMenus::setSaveInfo(const QString &summary, const QString &notice) {
    const bool available = !summary.isEmpty();
    m_home->setNotice(notice);
    m_homeSaveSummary->setText(summary);
    m_homeSaveSummary->setVisible(available);
    m_loadNotice->setText(notice.isEmpty() && !available
        ? QStringLiteral("暂无存档。返回首页，选择「继续游戏」即可开始种田。") : notice);
    m_loadNotice->setVisible(!m_loadNotice->text().isEmpty());
    m_confirmLoad->setEnabled(available);
    if (!available && currentWidget() == m_load) m_loadBack->setFocus();
}

void FarmMenus::showHome() {
    setCurrentWidget(m_home);
    m_home->continueButton()->setFocus();
}

void FarmMenus::leaveLoad() {
    setCurrentWidget(m_home);
    m_home->loadButton()->setFocus();
}

void FarmMenus::showPause(const QString &notice) {
    m_pauseNotice->setText(notice);
    m_pauseNotice->setVisible(!notice.isEmpty());
    setCurrentWidget(m_pause);
    m_resume->setFocus();
}

void FarmMenus::showGuide() {
    m_guideOrigin = currentWidget();
    setCurrentWidget(m_guide);
    m_back->setFocus();
}

void FarmMenus::leaveGuide() {
    setCurrentWidget(m_guideOrigin);
    (m_guideOrigin == m_home ? m_home->guideButton() : m_pauseGuide)->setFocus();
}

void FarmMenus::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        if (!event->isAutoRepeat()) {
            if (currentWidget() == m_guide) leaveGuide();
            else if (currentWidget() == m_load) leaveLoad();
            else if (currentWidget() == m_pause) emit resumeRequested();
            else if (currentWidget() == m_home) emit exitRequested();
        }
        event->accept();
        return;
    }
    QStackedWidget::keyPressEvent(event);
}
