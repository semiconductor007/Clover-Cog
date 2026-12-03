#ifndef TITLEPAGE_H
#define TITLEPAGE_H

#include <QPixmap>
#include <QWidget>
#include <array>

class QLabel;
class QPushButton;

class TitlePage final : public QWidget {
public:
    explicit TitlePage(QWidget *parent = nullptr);

    QPushButton *continueButton() const;
    QPushButton *loadButton() const;
    QPushButton *guideButton() const;
    void setNotice(const QString &text);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    class Button;
    void layoutScene();
    void select(int row);

    QPixmap m_scene;
    QPixmap m_title;
    QPixmap m_marker;
    std::array<Button *, 3> m_buttons{};
    QLabel *m_notice;
    QPointF m_origin;
    qreal m_scale = 1;
    int m_selected = 0;
};

#endif
