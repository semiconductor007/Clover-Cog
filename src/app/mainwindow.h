#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "economy/economyservice.h"
#include "core/gameclock.h"
#include "ui/itembar.h"
#include "map/mapwidget.h"
#include "player/rpg.h"
#include "storage/savemanager.h"
#include "map/seasonappearance.h"

#include <QCursor>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QLabel>
#include <QMainWindow>
#include <QPointer>

class DayNightOverlay;
class DemoControls;
class FarmPanel;
class FarmHud;
class QDialog;
class FarmMenus;
class QStackedWidget;
class QMediaPlayer;
class QMessageBox;
class QTimer;
class SceneTransition;
class SleepConfirmationOverlay;
class WakeSummaryPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    enum class Mode { Play, Demo };
    explicit MainWindow(QWidget *parent = nullptr, Mode mode = Mode::Play);
    int currentGameHour() const { return int(m_committedMinutes / 60 % 24); }
    int currentGameDay() const { return int(m_committedMinutes / (24 * 60)); }
    int currentGameMinute() const { return int(m_committedMinutes % 60); }

signals:
    void wakeSaved();

private slots:
    void updateTime();
    void sleepUntilMorning();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    friend class ClockUiTests;
    enum class ClockEvent { Tick, WakeUp, PassOut, Load, Save };
    enum class WakeSaveState { None, Saved, Failed };

    enum class Page { Home, Farm, Pause };
    void enterFarm(bool requireExistingSave);
    void pauseFarm();
    void resumeFarm();
    void showHome();
    void openDemoWindow();
    void startDemoFarm();
    void setDemoTime(int day, int hour, int minute);
    void refreshSaveInfo();
    bool readFarmSave(const QString &source, GameSaveData *data, QString *loadedPath) const;
    bool applyClock(ClockEvent event);
    void requestSleep();
    void finishSleepConfirmation(bool confirmed);
    bool recoverToMorning(qint64 from, bool passedOut);
    std::optional<QPoint> bedWakePosition() const;
    bool acceptPanelCommand(QDialog *panel);
    void moveInventoryStack(QDialog *panel, const StackMove &move);
    DayAdvanceResult processDayTransitions();
    void presentTime();
    void updateGameScale();
    void updateHud();
    void showStatus(const QString &message);
    void positionStatus();
    void openInventory();
    void openSeedShop();
    void openMarket();
    void openStorage();
    void finishStorageOpening();
    void cancelStorageOpening();
    void showFarmPanel(QDialog *dialog);
    void refreshOpenPanel();
    void refreshGameplayInput();
    void finishWakeSave();
    void leaveMorningPage();
    void showWakeSaveFailure();
    void resolveWakeSaveFailure(bool saved);
    void finishTrade(FarmPanel *dialog, const QString &receipt);
    bool saveGame(bool showError = true);
    bool writeGameSave(bool showError);
    bool loadGame(bool requireExistingSave);
    bool restoreGame(const GameSaveData &data);
    bool isCompatibleSave(const GameSaveData &data) const;

    const Mode m_mode;
    QPointer<MainWindow> m_demoWindow;
    DemoControls *m_demoControls = nullptr;
    QStackedWidget *m_pages;
    FarmMenus *m_menus;
    QTimer *m_tick;
    QTimer *m_autosave;
    QMediaPlayer *m_music;
    Page m_page = Page::Home;
    GameClock m_gameClock;
    // Map actions and saves use the last sampled time whose days have been settled.
    qint64 m_committedMinutes = GameConstants::WakeUpHour * 60;
    int m_lastProcessedDay = 0;
    int m_visibleDay = -1;
    bool m_saveEnabled = true;
    EconomyService m_economy;
    QPointer<QDialog> m_panelOpen;
    bool m_storageOpening = false;
    QPointer<QMessageBox> m_closePrompt;
    QPointer<QMessageBox> m_wakeSavePrompt;
    SleepConfirmationOverlay *m_sleepConfirmation;
    bool m_sleepConfirmWasPaused = false;
    QPointer<QMessageBox> m_bedRecoveryPrompt;
    struct MorningSummary {
        DayAdvanceResult result;
        bool passedOut;
        int previousDay;
    };
    std::optional<MorningSummary> m_morning;
    WakeSaveState m_wakeSaveState = WakeSaveState::None;
    bool m_discardOnClose = false;
    QPointer<QWidget> m_panelFocusBeforeFade;
    bool m_transitionActive = false;
    QWidget *m_gameCanvas;
    QGraphicsScene *m_gameScene;
    QGraphicsView *m_gameView;
    MapWidget *mapWidget;
    ImageMovementWidget *character;
    ItemBar *itemBar;
    SeasonAppearance m_seasons;
    DayNightOverlay *m_daylight;
    SceneTransition *m_transition;
    WakeSummaryPage *m_wakeSummary;
    FarmHud *m_hud;
    QLabel *m_suppliesLabel;
    QLabel *m_statusLabel;
    QTimer *m_statusTimer;
    QCursor customCursor;
    QCursor clickCursor;
};

#endif // MAINWINDOW_H
