#ifndef FARMMENUS_H
#define FARMMENUS_H

#include <QStackedWidget>

class QLabel;
class QPushButton;
class TitlePage;

class FarmMenus : public QStackedWidget {
    Q_OBJECT
public:
    explicit FarmMenus(QWidget *parent = nullptr, bool demo = false);
    void setSaveInfo(const QString &summary, const QString &notice);
    void showHome();
    void showPause(const QString &notice = {});

signals:
    void enterRequested(bool requireExistingSave);
    void inspectSaveRequested();
    void resumeRequested();
    void saveAndLeaveRequested();
    void exitRequested();
    void demoRequested();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void showGuide();
    void leaveGuide();
    void leaveLoad();

    TitlePage *m_home;
    QWidget *m_load;
    QWidget *m_pause;
    QWidget *m_guide;
    QWidget *m_guideOrigin = nullptr;
    QLabel *m_homeSaveSummary;
    QLabel *m_loadNotice;
    QLabel *m_pauseNotice;
    QPushButton *m_confirmLoad;
    QPushButton *m_loadBack;
    QPushButton *m_resume;
    QPushButton *m_pauseGuide;
    QPushButton *m_back;
};

#endif
