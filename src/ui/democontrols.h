#ifndef DEMOCONTROLS_H
#define DEMOCONTROLS_H

#include <QWidget>
#include <array>

class QPushButton;

class DemoControls final : public QWidget {
    Q_OBJECT
public:
    explicit DemoControls(QWidget *parent = nullptr);
    void setEnvironment(int hour, int seasonIndex);

signals:
    void hourRequested(int hour);
    void seasonRequested(int seasonIndex);
    void stageRequested(int stageIndex);

private:
    std::array<QPushButton *, 2> m_times{};
    std::array<QPushButton *, 4> m_seasons{};
};

#endif
