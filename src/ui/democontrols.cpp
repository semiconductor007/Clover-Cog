#include "democontrols.h"

#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
// Only a state reported by the running farm may be marked as active.
class EnvironmentButton final : public QPushButton {
public:
    using QPushButton::QPushButton;
protected:
    void nextCheckState() override {}
};

void prepareButton(QPushButton *button, const QString &name) {
    button->setObjectName(name);
    button->setFocusPolicy(Qt::TabFocus);
    button->setCursor(Qt::PointingHandCursor);
    button->setAutoDefault(false);
}
}

DemoControls::DemoControls(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("demoControls"));
    setAccessibleName(QStringLiteral("演示工具"));
    setStyleSheet(QStringLiteral(
        "QFrame#demoChoices { background: #40372d; border: 2px solid #8b6947; }"
        "QLabel { color: #f4e3be; font-size: 12px; }"
        "QPushButton { color: #493426; background: #e7c69b; border: 1px solid #9a754d;"
        " border-bottom: 2px solid #986b47; font-size: 12px; padding: 2px 4px; }"
        "QPushButton:hover { background: #f5dbaf; }"
        "QPushButton:checked, QPushButton#demoToggle { color: #fff0cc; background: #426248;"
        " border-color: #789167; border-bottom-color: #304936; }"
        "QPushButton:focus { border-color: #f8cf87; }"
        "QPushButton:pressed { background: #b99466; }"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);
    layout->setSizeConstraint(QLayout::SetFixedSize);
    auto *toggle = new QPushButton(QStringLiteral("收起演示 ▴"), this);
    prepareButton(toggle, QStringLiteral("demoToggle"));
    toggle->setCheckable(true);
    toggle->setChecked(true);
    layout->addWidget(toggle);

    auto *choices = new QFrame(this);
    choices->setObjectName(QStringLiteral("demoChoices"));
    auto *grid = new QGridLayout(choices);
    grid->setContentsMargins(5, 4, 5, 4);
    grid->setSpacing(3);
    const QStringList headings{QStringLiteral("昼夜"), QStringLiteral("季节"), QStringLiteral("作物")};
    for (int row = 0; row < headings.size(); ++row)
        grid->addWidget(new QLabel(headings[row], choices), row, 0);

    const QStringList times{QStringLiteral("白天 09:00"), QStringLiteral("夜晚 21:00")};
    for (int i = 0; i < int(m_times.size()); ++i) {
        auto *time = new EnvironmentButton(times[i], choices);
        prepareButton(time, i == 0 ? QStringLiteral("demoDay") : QStringLiteral("demoNight"));
        time->setCheckable(true);
        m_times[i] = time;
        connect(time, &QPushButton::clicked, this, [this, i]{ emit hourRequested(i == 0 ? 9 : 21); });
        grid->addWidget(time, 0, 1 + i*2, 1, 2);
    }
    const QStringList seasons{QStringLiteral("春"), QStringLiteral("夏"), QStringLiteral("秋"), QStringLiteral("冬")};
    const QStringList seasonNames{QStringLiteral("demoSpring"), QStringLiteral("demoSummer"),
                                  QStringLiteral("demoAutumn"), QStringLiteral("demoWinter")};
    const QStringList stages{QStringLiteral("播种"), QStringLiteral("幼苗"), QStringLiteral("生长"), QStringLiteral("成熟")};
    const QStringList stageNames{QStringLiteral("demoSown"), QStringLiteral("demoSprout"),
                                 QStringLiteral("demoGrowing"), QStringLiteral("demoMature")};
    for (int i = 0; i < int(m_seasons.size()); ++i) {
        auto *season = new EnvironmentButton(seasons[i], choices);
        prepareButton(season, seasonNames[i]);
        season->setCheckable(true);
        m_seasons[i] = season;
        connect(season, &QPushButton::clicked, this, [this, i]{ emit seasonRequested(i); });
        grid->addWidget(season, 1, i+1);

        auto *stage = new QPushButton(stages[i], choices);
        prepareButton(stage, stageNames[i]);
        connect(stage, &QPushButton::clicked, this, [this, i]{ emit stageRequested(i); });
        grid->addWidget(stage, 2, i+1);
        grid->setColumnStretch(i+1, 1);
    }
    layout->addWidget(choices);
    connect(toggle, &QPushButton::toggled, this, [choices, toggle](bool open) {
        choices->setVisible(open);
        toggle->setText(open ? QStringLiteral("收起演示 ▴") : QStringLiteral("演示工具 ▾"));
    });
}

void DemoControls::setEnvironment(int hour, int seasonIndex) {
    const bool day = hour >= 6 && hour < 18;
    m_times[0]->setChecked(day);
    m_times[1]->setChecked(!day);
    for (int i = 0; i < int(m_seasons.size()); ++i)
        m_seasons[i]->setChecked(i == seasonIndex);
}
