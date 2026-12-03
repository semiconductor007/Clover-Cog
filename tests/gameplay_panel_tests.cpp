#include <QtTest>
#include <algorithm>
#include <QAudioOutput>
#include <QAudioDevice>
#include <QAudioDecoder>
#include <QMediaDevices>
#include <QSoundEffect>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QGraphicsProxyWidget>
#include <QGraphicsView>
#include <QJsonDocument>
#include <QJsonObject>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QSpinBox>
#include <QTabBar>
#include <QTabWidget>
#include <QWheelEvent>
#include <QTemporaryDir>
#include <QTimer>
#include <memory>

#include "app/mainwindow.h"
#include "ui/slotgrid.h"
#include "map/mapdata.h"
#include "storage/savemanager.h"

namespace {
QByteArray readBytes(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool writeBytes(const QString &path, const QByteArray &bytes) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.flush();
}

void showGame(MainWindow &game) {
    if (auto *audio = game.findChild<QAudioOutput *>()) {
        audio->setMuted(true);
    }
    game.show();
    game.activateWindow();
    QCoreApplication::processEvents();
    auto *enter = game.findChild<QPushButton *>("enterFarm");
    QVERIFY(enter && enter->isVisible());
    QTest::mouseClick(enter, Qt::LeftButton);
    QCoreApplication::processEvents();
}

QDialog *panel(const QString &name) {
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        if (widget->isVisible() && widget->objectName() == name) {
            return qobject_cast<QDialog *>(widget);
        }
    }
    return nullptr;
}

void finishMorning(MainWindow &game) {
    auto *button = game.findChild<QPushButton *>("continueMorning");
    QTRY_VERIFY_WITH_TIMEOUT((button = game.findChild<QPushButton *>("continueMorning")) && button->isVisible(), 3000);
    QTest::mouseClick(button, Qt::LeftButton);
}

MapWidget *gameMap(MainWindow &game) {
    auto *view = game.findChild<QGraphicsView *>();
    if (!view) {
        return nullptr;
    }
    for (QGraphicsItem *item : view->scene()->items()) {
        auto *proxy = qgraphicsitem_cast<QGraphicsProxyWidget *>(item);
        if (proxy && proxy->widget()) {
            if (auto *map = proxy->widget()->findChild<MapWidget *>()) {
                return map;
            }
        }
    }
    return nullptr;
}

QWidget *demoTools(MainWindow &game, MapWidget *map) {
    if (auto *tools = game.findChild<QWidget *>("demoControls")) return tools;
    return map->window()->findChild<QWidget *>("demoControls");
}

QPoint viewportPointForTile(QGraphicsView *view, MapWidget *map, const QPoint &tile) {
    QWidget *canvas = map->window();
    if (!view || !canvas->graphicsProxyWidget()) return {-1, -1};
    const QPoint point(tile.x() * map->tileWidth() + map->tileWidth() / 2 - map->offsetX(),
                       tile.y() * map->tileHeight() + map->tileHeight() / 2 - map->offsetY());
    return view->mapFromScene(canvas->graphicsProxyWidget()->mapToScene(map->mapTo(canvas, point)));
}

bool clickMapTile(MainWindow &game, MapWidget *map, const QPoint &tile) {
    auto *view = game.findChild<QGraphicsView *>();
    const QPoint screen = viewportPointForTile(view, map, tile);
    if (!view || !view->viewport()->rect().contains(screen)) return false;
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, screen);
    return true;
}
}

class GameplayPanelTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init();
    void cleanup();
    void normalFarmOffersDemoOnlyFromPause();
    void demoJumpsPreserveFarmAndPauseGuards();
    void demoCropStagesHarvestWithoutTouchingSave();
    void wakeSoundResource();
    void wakeSoundDropsUnavailableCues_data();
    void wakeSoundDropsUnavailableCues();
    void wakeSoundPlaysOncePerNotification();
    void wakeSoundWithoutOutput();
    void wakeSoundIgnoresNaturalSeasonChange();
    void emptySlotKeepsNewFarmUnstarted();
    void homeGuideLeavesFilesUntouched();
    void missingSaveAtConfirmationStaysInMenu();
    void pauseSaveFailureStaysInFarm();
    void closeSaveFailure_data();
    void closeSaveFailure();
    void unsupportedLegacyFilesRemainAlongsideNewGame();
    void migrateVersionTwo_data();
    void migrateVersionTwo();
    void invalidPlayerPositionRecoversFromBackup();
    void damagedCurrentFilesRemainUntouched();
    void buySelectAndUseFertilizer();
    void inventoryHotkeyEverywhere_data();
    void inventoryHotkeyEverywhere();
    void dragToToolbarPersistsLayout();
    void canRefillsAtTheWell_data();
    void canRefillsAtTheWell();
    void purchasedToolsSurviveReopening();
    void sellAtMarket();
    void stationInteractionReach_data();
    void stationInteractionReach();
    void continueVersionThreeNextToNewFence();
    void fullBackpackAtStorage();
    void newFarmFinancesItsNextCrop();
    void inspectCropSellWoodAndContinue();

private:
    std::unique_ptr<QTemporaryDir> m_directory;
    MapData m_mapData;
    GameSaveData m_fixture;
    QPoint m_field{12, 9};

    QString path() const { return SaveManager::defaultSavePath(); }
    QString oldPath() const { return SaveManager::legacySavePath(); }
    QPoint stationPosition(const QPoint &tile) const;
};

void GameplayPanelTests::inventoryHotkeyEverywhere_data() {
    QTest::addColumn<QPoint>("tile");
    QTest::newRow("field") << QPoint(24, 12);
    QTest::newRow("bed") << QPoint(25, 8);
    QTest::newRow("shop") << QPoint(33, 18);
    QTest::newRow("chest") << QPoint(31, 21);
}

void GameplayPanelTests::dragToToolbarPersistsLayout() {
    QVERIFY(SaveManager::save(path(),m_fixture));
    {
        MainWindow game;showGame(game);game.resize(1000,800);QCoreApplication::processEvents();
        auto *map=gameMap(game);QVERIFY(map);
        auto *player=map->findChild<ImageMovementWidget *>();
        auto *bar=map->parentWidget()->findChild<ItemBar *>();QVERIFY(player && bar);
        QTest::keyClick(player,Qt::Key_E);QTRY_VERIFY(panel("inventoryDialog"));
        auto *grid=dynamic_cast<SlotGrid *>(panel("inventoryDialog")->findChild<QWidget *>("bagSlots"));QVERIFY(grid);
        QTest::mousePress(grid,Qt::LeftButton,{},grid->cellRect(2).center());
        QTest::mouseMove(grid,grid->cellRect(0).center());
        QTest::mouseRelease(grid,Qt::LeftButton,{},grid->cellRect(0).center());
        QCOMPARE(grid->cells()[0].item,StackItem::seed(CropType::Wheat));
        QTest::mouseClick(grid,Qt::RightButton,{},grid->cellRect(0).center());
        QCOMPARE(grid->cells()[0].quantity,5);
        int split=-1;for(int i=0;i<21;++i) if(i!=0 && grid->cells()[i].item==StackItem::seed(CropType::Wheat)) split=i;
        QVERIFY(split>=0);
        const QPoint destination=grid->mapFromGlobal(SlotDropSurface::globalPoint(bar,QPoint(20,34)));
        QTest::mousePress(grid,Qt::LeftButton,{},grid->cellRect(split).center());
        QTest::mouseMove(grid,destination);
        QTest::mouseRelease(grid,Qt::LeftButton,{},destination);
        QCOMPARE(grid->cells()[0].quantity,6);QCOMPARE(grid->cells()[split].item,0);
        QTest::mouseClick(grid,Qt::LeftButton,{},grid->cellRect(0).center());
        QTRY_VERIFY(!panel("inventoryDialog"));QCOMPARE(bar->selectedSlot(),0);
        QCOMPARE(player->getCurrentTool().type,ToolType::Wheat);
        QVERIFY(game.close());
    }
    GameSaveData saved;QVERIFY(SaveManager::load(path(),&saved));
    QCOMPARE(saved.economy.bagSlots[0].item,StackItem::seed(CropType::Wheat));
    QCOMPARE(saved.economy.bagSlots[0].quantity,6);QCOMPARE(saved.economy.bagSlots[2].item,StackItem::Hoe);
    QCOMPARE(saved.economy.coins,m_fixture.economy.coins);
    MainWindow reopened;showGame(reopened);auto *map=gameMap(reopened);QVERIFY(map);
    QTest::keyClick(map->findChild<ImageMovementWidget *>(),Qt::Key_E);QTRY_VERIFY(panel("inventoryDialog"));
    auto *grid=dynamic_cast<SlotGrid *>(panel("inventoryDialog")->findChild<QWidget *>("bagSlots"));QVERIFY(grid);
    QCOMPARE(grid->cells()[0].quantity,6);QCOMPARE(grid->cells()[2].item,StackItem::Hoe);
    QTest::keyClick(grid,Qt::Key_Escape);QTRY_VERIFY(!panel("inventoryDialog"));QVERIFY(reopened.close());
}

void GameplayPanelTests::inventoryHotkeyEverywhere() {
    QFETCH(QPoint, tile);
    auto fixture = m_fixture;
    fixture.economy.seedCounts[static_cast<int>(CropType::Carrot)] = 2;
    fixture.economy.seedCounts[static_cast<int>(CropType::Beet)] = 2;
    fixture.economy.fertilizerCount = 3;
    fixture.playerPosition = stationPosition(tile);
    QVERIFY(SaveManager::save(path(), fixture));
    MainWindow game;
    showGame(game);
    auto *map = gameMap(game);
    QVERIFY(map);
    auto *player = map->parentWidget()->findChild<ImageMovementWidget *>();
    QVERIFY(player);
    const QPoint position = player->absolutePosition();
    QTest::keyClick(player, Qt::Key_E);
    QTRY_VERIFY(panel("inventoryDialog"));
    QVERIFY(!panel("shopDialog"));
    QVERIFY(!game.findChild<QWidget *>("sleepConfirmation")->isVisible());
    QVERIFY(map->isInputBlocked());
    auto *bag = panel("inventoryDialog");
    QVERIFY(bag->windowFlags().testFlag(Qt::FramelessWindowHint));
    auto *close = bag->findChild<QPushButton *>("closePanel");
    QVERIFY(close && close->isVisible() && close->text() == QStringLiteral("×"));
    QKeyEvent repeat(QEvent::KeyPress, Qt::Key_E, Qt::NoModifier, {}, true);
    QApplication::sendEvent(QApplication::focusWidget(), &repeat);
    QVERIFY(bag->isVisible());
    QTest::keyPress(player, Qt::Key_D);
    QTest::qWait(100);
    QTest::keyRelease(player, Qt::Key_D);
    QCOMPARE(player->absolutePosition(), position);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_E);
    QTRY_VERIFY(!panel("inventoryDialog"));
    QTRY_VERIFY(!map->isInputBlocked());
    QTRY_VERIFY(QApplication::focusWidget());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    QTRY_VERIFY(panel("inventoryDialog"));
    QTRY_VERIFY(QApplication::focusWidget() &&
                QApplication::focusWidget()->window() == panel("inventoryDialog"));
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape);
    QTRY_VERIFY(!panel("inventoryDialog"));
    auto *bar = map->parentWidget()->findChild<ItemBar *>();
    QVERIFY(bar);
    for (ToolType tool : PlayableTools) {
        QTest::keyClick(player, Qt::Key_E);
        QTRY_VERIFY(panel("inventoryDialog"));
        auto *grid=dynamic_cast<SlotGrid *>(panel("inventoryDialog")->findChild<QWidget *>("bagSlots"));
        QVERIFY(grid);
        int index=-1; for(int i=0;i<7;++i) if(grid->cells()[i].item==StackItem::fromTool(tool)) index=i;
        QVERIFY(index>=0);
        QTest::mouseClick(grid,Qt::LeftButton,{},grid->cellRect(index).center());
        QTRY_VERIFY(!panel("inventoryDialog"));
        QCOMPARE(bar->selectedTool(), tool);
        QCOMPARE(player->getCurrentTool().type, tool);
    }
    QTest::keyClick(player, Qt::Key_0);
    QCOMPARE(bar->selectedTool(), ToolType::EmptyHand);
    QCOMPARE(player->getCurrentTool().type, ToolType::EmptyHand);
    QVERIFY(game.close());
    GameSaveData saved;
    QVERIFY(SaveManager::load(path(), &saved));
    for (CropType crop : CropCatalog::cropTypes()) {
        const int id = static_cast<int>(crop);
        QCOMPARE(saved.economy.inventoryCounts.value(id), fixture.economy.inventoryCounts.value(id));
        QCOMPARE(saved.economy.seedCounts.value(id), fixture.economy.seedCounts.value(id));
    }
    QCOMPARE(saved.economy.coins, fixture.economy.coins);
    QCOMPARE(saved.economy.fertilizerCount, fixture.economy.fertilizerCount);
}

QPoint GameplayPanelTests::stationPosition(const QPoint &tile) const {
    // Saved positions are measured at the top left of a 48 x 48 player.
    return QPoint(tile.x() * m_mapData.tileWidth + m_mapData.tileWidth / 2 - 24,
                  tile.y() * m_mapData.tileHeight + m_mapData.tileHeight / 2 - 24);
}

void GameplayPanelTests::initTestCase() {
    QString error;
    QVERIFY2(MapLoader::load(QStringLiteral(":/map/map6.tmj"), &m_mapData, &error),
             qPrintable(error));
    WorldState world;
    world.initialize(m_mapData);
    m_fixture.world = world.snapshot();
    m_fixture.world.cultivatedLayer[m_field.y()][m_field.x()] = GameConstants::CultivatedTileGid;
    m_fixture.world.crops.append({m_field, CropType::Wheat, 0, 0, false, false});
    m_fixture.gameMinutes = 8 * 60;
    m_fixture.playerPosition = stationPosition(QPoint(33, 18));
    m_fixture.economy = EconomyService().state();
    m_fixture.economy.coins = 43;
}

void GameplayPanelTests::init() {
    QCoreApplication::setOrganizationName(QString());
    QCoreApplication::setApplicationName(QStringLiteral("CloverCog-location-test"));
    const QDir parent = QFileInfo(
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).dir();
    QVERIFY(parent.mkpath(QStringLiteral(".")));
    m_directory = std::make_unique<QTemporaryDir>(parent.filePath(QStringLiteral("CloverCog-test-XXXXXX")));
    QVERIFY(m_directory->isValid());
    QCoreApplication::setApplicationName(QFileInfo(m_directory->path()).fileName());
    // Refuse to create a game until both save paths resolve to this unique directory.
    QCOMPARE(QFileInfo(path()).absolutePath(), m_directory->path());
    QCOMPARE(QFileInfo(oldPath()).absolutePath(), m_directory->path());
}

void GameplayPanelTests::cleanup() {
    m_directory.reset();
}

void GameplayPanelTests::normalFarmOffersDemoOnlyFromPause() {
    MainWindow game;
    showGame(game);
    auto *map = gameMap(game);
    QVERIFY(map);
    QVERIFY(!demoTools(game, map));
    auto *launch = game.findChild<QPushButton *>("launchDemoFarm");
    QVERIFY(launch && !launch->isVisible());
    QTest::keyClick(game.findChild<QGraphicsView *>(), Qt::Key_Escape);
    QTRY_VERIFY(launch->isVisible() && launch->isEnabled());
    const int pausedDay = game.currentGameDay(), pausedHour = game.currentGameHour();
    const auto demos = [&] {
        QList<MainWindow *> result;
        for (auto *window : QApplication::topLevelWidgets()) {
            auto *other = qobject_cast<MainWindow *>(window);
            if (other && other != &game && other->isVisible()) result.append(other);
        }
        return result;
    };
    QTest::mouseClick(launch, Qt::LeftButton);
    QTRY_COMPARE(demos().size(), 1);
    auto *demo = demos().first();
    QVERIFY(demo->isFullScreen());
    auto *demoMap = gameMap(*demo);
    QVERIFY(demoMap && demoTools(*demo, demoMap));
    launch->click();
    QCoreApplication::processEvents();
    QCOMPARE(demos(), QList<MainWindow *>{demo});
    QVERIFY(demo->close());
    QTRY_VERIFY(demos().isEmpty());
    QVERIFY(launch->isVisible() && map->isInputBlocked());
    QCOMPARE(game.currentGameDay(), pausedDay);
    QCOMPARE(game.currentGameHour(), pausedHour);
    QVERIFY(game.close());
}

void GameplayPanelTests::demoJumpsPreserveFarmAndPauseGuards() {
    MainWindow demo(nullptr, MainWindow::Mode::Demo);
    demo.show();
    auto *map = gameMap(demo);
    auto *view = demo.findChild<QGraphicsView *>();
    QVERIFY(map && view && view->isVisible());
    auto *tools = demoTools(demo, map);
    QVERIFY(tools && tools->isVisible());
    auto *day = tools->findChild<QPushButton *>("demoDay");
    auto *night = tools->findChild<QPushButton *>("demoNight");
    auto *mature = tools->findChild<QPushButton *>("demoMature");
    auto *toggle = tools->findChild<QPushButton *>("demoToggle");
    QVERIFY(day && night && mature && toggle);
    QTest::mouseClick(toggle, Qt::LeftButton);
    QVERIFY(!day->isVisible());
    QTest::mouseClick(toggle, Qt::LeftButton);
    QVERIFY(day->isVisible());
    QTest::mouseClick(day, Qt::LeftButton);
    QCOMPARE(demo.currentGameHour(), 9);
    QCOMPARE(demo.currentGameMinute(), 0);
    QTest::mouseClick(night, Qt::LeftButton);
    QCOMPARE(demo.currentGameHour(), 21);
    QCOMPARE(demo.currentGameMinute(), 0);

    const auto before = map->worldSnapshot();
    QVERIFY(!before.crops.isEmpty());
    const QPoint tile = before.crops.first().tilePos;
    if (!before.wateredTiles.contains(tile)) QVERIFY(map->waterTile(tile));
    const auto watered = map->worldSnapshot();
    const auto firstDay = SeasonCalendar::dateForDay(demo.currentGameDay());
    QVERIFY(firstDay.season == Season::Spring);
    QSignalSpy wake(&demo, &MainWindow::wakeSaved);
    const char *const buttons[] = {"demoSummer", "demoAutumn", "demoWinter", "demoSpring"};
    for (int i = 0; i < 4; ++i) {
        auto *button = tools->findChild<QPushButton *>(buttons[i]);
        QVERIFY(button && button->isVisible());
        const int previousDay = demo.currentGameDay();
        QTest::mouseClick(button, Qt::LeftButton);
        const auto date = SeasonCalendar::dateForDay(demo.currentGameDay());
        QCOMPARE(demo.currentGameDay(), previousDay + SeasonCalendar::DaysPerSeason);
        QCOMPARE(date.season, static_cast<Season>((i + 1) % 4));
        QCOMPARE(date.dayOfSeason, firstDay.dayOfSeason);
        QCOMPARE(date.year, firstDay.year + (i == 3 ? 1 : 0));
        QCOMPARE(demo.currentGameHour(), 21);
        QVERIFY(!map->isInputBlocked());
        const auto after = map->worldSnapshot();
        QCOMPARE(after.wateredTiles, watered.wateredTiles);
        QCOMPARE(after.cultivatedLayer, watered.cultivatedLayer);
        QCOMPARE(after.crops.size(), watered.crops.size());
        for (const auto &crop : after.crops) {
            const auto previous = std::find_if(watered.crops.cbegin(), watered.crops.cend(),
                [&](const SavedCropState &c) { return c.tilePos == crop.tilePos; });
            QVERIFY(previous != watered.crops.cend());
            QCOMPARE(crop.growthDays, previous->growthDays);
        }
    }
    QCOMPARE(wake.count(), 0);
    QTest::keyClick(view, Qt::Key_Escape);
    QTRY_VERIFY(map->isInputBlocked());
    const auto paused = map->worldSnapshot();
    day->click();
    mature->click();
    QCOMPARE(demo.currentGameHour(), 21);
    const auto stillPaused = map->worldSnapshot();
    QCOMPARE(stillPaused.crops.size(), paused.crops.size());
    for (qsizetype i = 0; i < paused.crops.size(); ++i) {
        QCOMPARE(stillPaused.crops.at(i).tilePos, paused.crops.at(i).tilePos);
        QCOMPARE(stillPaused.crops.at(i).growthDays, paused.crops.at(i).growthDays);
    }
    auto *resume = demo.findChild<QPushButton *>("resumeFarm");
    QVERIFY(resume && resume->isVisible());
    QTest::mouseClick(resume, Qt::LeftButton);
    QTRY_VERIFY(!map->isInputBlocked());
    QVERIFY(demo.close());
    QVERIFY(!QFileInfo::exists(path()));
    QVERIFY(!QFileInfo::exists(path() + ".bak"));
}

void GameplayPanelTests::demoCropStagesHarvestWithoutTouchingSave() {
    const auto backupPath = path() + ".bak";
    auto ordinary = m_fixture;
    ordinary.gameMinutes = 18 * 1440LL + 15 * 60;
    ordinary.lastProcessedDay = 18;
    ordinary.world.lastCompletedDay = 17;
    QVERIFY(SaveManager::save(path(), ordinary));
    ordinary.economy.coins += 3;
    QVERIFY(SaveManager::save(path(), ordinary));
    const auto original = readBytes(path());
    const auto backup = readBytes(backupPath);
    QVERIFY(!original.isEmpty() && !backup.isEmpty() && original != backup);

    MainWindow demo(nullptr, MainWindow::Mode::Demo);
    demo.show();
    auto *map = gameMap(demo);
    QVERIFY(map);
    auto *tools = demoTools(demo, map);
    QVERIFY(tools && tools->isVisible());
    QVERIFY(demo.currentGameDay() != ordinary.lastProcessedDay);
    const auto start = map->worldSnapshot();
    QVERIFY(!start.crops.isEmpty());
    const char *const stages[] = {"demoSown", "demoSprout", "demoGrowing", "demoMature"};
    for (int stage : {3, 0, 1, 2, 3}) {
        auto *button = tools->findChild<QPushButton *>(stages[stage]);
        QVERIFY(button && button->isVisible());
        QTest::mouseClick(button, Qt::LeftButton);
        const auto snapshot = map->worldSnapshot();
        QCOMPARE(snapshot.crops.size(), start.crops.size());
        for (const auto &crop : snapshot.crops) {
            const auto &catalog = CropCatalog::definition(crop.type);
            QCOMPARE(CropCatalog::stageGid(crop.type, crop.growthDays), catalog.stageGids.at(stage));
            QCOMPARE(crop.growthDays == catalog.growthDays, stage == 3);
        }
    }
    auto *player = map->findChild<ImageMovementWidget *>();
    QVERIFY(player);
    QTest::keyClick(player, Qt::Key_0);
    QSignalSpy harvest(map, &MapWidget::cropHarvested);
    for (const auto &crop : start.crops) {
        QVERIFY(player->restorePosition(stationPosition(crop.tilePos)));
        QVERIFY(clickMapTile(demo, map, crop.tilePos));
    }
    QCOMPARE(harvest.count(), start.crops.size());
    QVERIFY(map->worldSnapshot().crops.isEmpty());
    auto *sprout = tools->findChild<QPushButton *>("demoSprout");
    QTest::mouseClick(sprout, Qt::LeftButton);
    const auto replanted = map->worldSnapshot();
    QCOMPARE(replanted.crops.size(), start.crops.size());
    for (const auto &crop : replanted.crops) {
        const auto &catalog = CropCatalog::definition(crop.type);
        QCOMPARE(CropCatalog::stageGid(crop.type, crop.growthDays), catalog.stageGids.at(1));
    }
    QTest::keyClick(demo.findChild<QGraphicsView *>(), Qt::Key_Escape);
    auto *finish = demo.findChild<QPushButton *>("saveReturnHome");
    QTRY_VERIFY(finish && finish->isVisible());
    QTest::mouseClick(finish, Qt::LeftButton);
    QTRY_VERIFY(!demo.isVisible());
    QCOMPARE(readBytes(path()), original);
    QCOMPARE(readBytes(backupPath), backup);
}

void GameplayPanelTests::wakeSoundResource() {
    QFile wav(QStringLiteral(":/sounds/sleep_success.wav"));
    QVERIFY(wav.open(QIODevice::ReadOnly));
    bool decodedSamples = false;
    bool nonSilent = false;
    QAudioDecoder decoder;
    decoder.setSourceDevice(&wav);
    QSignalSpy finished(&decoder, &QAudioDecoder::finished);
    connect(&decoder, &QAudioDecoder::bufferReady, &decoder, [&] {
        const QAudioBuffer buffer = decoder.read();
        if (!buffer.isValid()) return;
        decodedSamples |= buffer.sampleCount() > 0;
        const auto format = buffer.format();
        const char *samples = buffer.constData<char>();
        for (int i = 0; i < buffer.sampleCount(); ++i) {
            nonSilent |= qAbs(format.normalizedSampleValue(
                samples + i * format.bytesPerSample())) > 0.00001f;
        }
    });
    decoder.start();
    QTRY_VERIFY_WITH_TIMEOUT(finished.count() > 0 || decoder.error() != QAudioDecoder::NoError, 5000);
    QVERIFY2(decoder.error() == QAudioDecoder::NoError, qPrintable(decoder.errorString()));
    QVERIFY(decodedSamples);
    QVERIFY(nonSilent);
}

void GameplayPanelTests::wakeSoundDropsUnavailableCues_data() {
    QTest::addColumn<QString>("mode");
    for (const char *mode : {"muted", "zero-volume", "empty-source", "missing-source"})
        QTest::newRow(mode) << QString::fromLatin1(mode);
}

void GameplayPanelTests::wakeSoundDropsUnavailableCues() {
    QFETCH(QString, mode);
    MainWindow game;
    auto *wake = game.findChild<QSoundEffect *>("wakeSound");
    QVERIFY(wake);
    QCOMPARE(game.findChildren<QSoundEffect *>("wakeSound").size(), 1);
    QCOMPARE(wake->source(), QUrl(QStringLiteral("qrc:/sounds/sleep_success.wav")));
    QCOMPARE(wake->volume(), 0.35f);
    QCOMPARE(wake->loopCount(), 1);
    QTRY_VERIFY(wake->status() != QSoundEffect::Loading);

    const QUrl originalSource = wake->source();
    if (mode == "muted") wake->setMuted(true);
    else if (mode == "zero-volume") wake->setVolume(0);
    else if (mode == "empty-source") wake->setSource(QUrl());
    else wake->setSource(QUrl(QStringLiteral("qrc:/sounds/does-not-exist.wav")));
    QSignalSpy changes(wake, &QSoundEffect::playingChanged);
    // This is an injected notification, not a claim that the baseline save code emits it.
    for (int i = 0; i < 20; ++i) game.wakeSaved();
    QTimer heartbeat;
    heartbeat.setSingleShot(true);
    QSignalSpy heartbeats(&heartbeat, &QTimer::timeout);
    heartbeat.start(0);
    QTRY_COMPARE(heartbeats.count(), 1);
    QTRY_VERIFY(wake->status() != QSoundEffect::Loading);
    QVERIFY(!wake->isPlaying());
    QCOMPARE(changes.count(), 0);

    // Recovering sound later must not replay a stale successful save.
    wake->setMuted(false);
    wake->setVolume(0.0001f);
    wake->setSource(originalSource);
    QTRY_VERIFY(wake->status() != QSoundEffect::Loading);
    QTest::qWait(450);
    QCOMPARE(changes.count(), 0);
    QVERIFY(!QFileInfo::exists(path()));
}

void GameplayPanelTests::wakeSoundPlaysOncePerNotification() {
    if (QMediaDevices::defaultAudioOutput().isNull())
        QSKIP("No output device: resource/failure tests still run; playback requires a device.");
    MainWindow game;
    auto *wake = game.findChild<QSoundEffect *>("wakeSound");
    QVERIFY(wake);
    QTRY_COMPARE(wake->status(), QSoundEffect::Ready);
    wake->setVolume(0.0001f); // Machine playback assertion, not a listening test.
    QSignalSpy changes(wake, &QSoundEffect::playingChanged);
    auto starts = std::make_shared<int>(0);
    connect(wake, &QSoundEffect::playingChanged, wake, [wake, starts] {
        if (wake->isPlaying()) ++*starts;
    });
    // The upstream owner deduplicates each sleep; overlapping notifications are also ignored.
    game.wakeSaved();
    QVERIFY(wake->isPlaying());
    for (int i = 0; i < 20; ++i) game.wakeSaved();
    QCOMPARE(*starts, 1);
    QTRY_VERIFY_WITH_TIMEOUT(!wake->isPlaying(), 2000);
    QTest::qWait(450);
    QCOMPARE(*starts, 1);
    QCOMPARE(changes.count(), 2);
    // A later, distinct successful sleep must still be allowed to sound.
    game.wakeSaved();
    QCOMPARE(*starts, 2);
    QTRY_VERIFY_WITH_TIMEOUT(!wake->isPlaying(), 2000);
    QCOMPARE(changes.count(), 4);
    QVERIFY(!QFileInfo::exists(path()));
}

void GameplayPanelTests::wakeSoundWithoutOutput() {
    if (!QMediaDevices::defaultAudioOutput().isNull())
        QSKIP("Requires a process without a default output device; normal playback is tested separately.");
    GameSaveData before = m_fixture;
    before.gameMinutes = 22 * 60;
    before.playerPosition = stationPosition({25, 8});
    QVERIFY(SaveManager::save(path(), before));
    MainWindow game;
    auto *wake = game.findChild<QSoundEffect *>("wakeSound");
    QVERIFY(wake);
    QTRY_VERIFY(wake->status() != QSoundEffect::Loading);
    wake->setVolume(0.0001f);
    QSignalSpy changes(wake, &QSoundEffect::playingChanged);
    showGame(game);
    auto *map = gameMap(game);
    QVERIFY(map);
    for (int i = 0; i < 20; ++i) game.wakeSaved();
    QVERIFY(QMetaObject::invokeMethod(&game, "sleepUntilMorning", Qt::DirectConnection));
    QTRY_COMPARE_WITH_TIMEOUT(game.currentGameDay(), 1, 4000);
    finishMorning(game);
    QTRY_VERIFY_WITH_TIMEOUT(!map->isInputBlocked(), 3000);
    QCOMPARE(game.currentGameHour(), 6);
    QCOMPARE(changes.count(), 0);
    QVERIFY(!wake->isPlaying());
    QVERIFY(game.close());
}

void GameplayPanelTests::wakeSoundIgnoresNaturalSeasonChange() {
    GameSaveData before = m_fixture;
    before.gameMinutes = 27 * 1440 + 1439; // Winter ends naturally at midnight.
    before.lastProcessedDay = 27;
    before.world.lastCompletedDay = 26;
    QVERIFY(SaveManager::save(path(), before));
    MainWindow game;
    auto *wake = game.findChild<QSoundEffect *>("wakeSound");
    QVERIFY(wake);
    wake->setVolume(0.0001f);
    QSignalSpy changes(wake, &QSoundEffect::playingChanged);
    QSignalSpy notifications(&game, &MainWindow::wakeSaved);
    showGame(game);
    auto *map = gameMap(game);
    QVERIFY(map);
    QTRY_COMPARE_WITH_TIMEOUT(game.currentGameDay(), 28, 4000);
    QTRY_VERIFY_WITH_TIMEOUT(!map->isInputBlocked(), 3000);
    QCOMPARE(notifications.count(), 0);
    QCOMPARE(changes.count(), 0);
    QVERIFY(!wake->isPlaying());
    QVERIFY(game.close());
}

void GameplayPanelTests::emptySlotKeepsNewFarmUnstarted() {
    MainWindow game;
    game.show();
    game.activateWindow();
    auto *enter = game.findChild<QPushButton *>("enterFarm");
    auto *load = game.findChild<QPushButton *>("loadFarm");
    auto *guide = game.findChild<QPushButton *>("homeGuide");
    auto *notice = game.findChild<QLabel *>("loadNotice");
    auto *summary = game.findChild<QLabel *>("homeSaveSummary");
    auto *confirm = game.findChild<QPushButton *>("confirmLoad");
    auto *back = game.findChild<QPushButton *>("loadBack");
    QVERIFY(enter && load && guide && notice && summary && confirm && back);
    QVERIFY(enter->isVisible() && load->isVisible() && guide->isVisible());
    QCOMPARE(enter->text(), QStringLiteral("继续游戏"));
    QCOMPARE(load->text(), QStringLiteral("读取存档"));
    QCOMPARE(guide->text(), QStringLiteral("玩法介绍"));
    QVERIFY(enter->mapTo(&game, QPoint()).y() + enter->height() <= load->mapTo(&game, QPoint()).y());
    QVERIFY(load->mapTo(&game, QPoint()).y() + load->height() <= guide->mapTo(&game, QPoint()).y());
    QTRY_VERIFY(enter->hasFocus());
    QTest::keyClick(enter, Qt::Key_Up);
    QTRY_VERIFY(guide->hasFocus());
    QTest::keyClick(guide, Qt::Key_Down);
    QTRY_VERIFY(enter->hasFocus());
    QTest::keyClick(enter, Qt::Key_Down);
    QTRY_VERIFY(load->hasFocus());
    QTest::keyClick(load, Qt::Key_Return);
    QVERIFY(back->isVisible() && confirm->isVisible() && !confirm->isEnabled());
    QVERIFY(notice->isVisible() && !notice->text().isEmpty());
    QVERIFY(!summary->isVisible());
    QTest::keyClick(back, Qt::Key_Escape);
    QTRY_VERIFY(load->isVisible() && load->hasFocus());
    QVERIFY(game.close());
    QVERIFY(!QFileInfo::exists(path()));
    QVERIFY(!QFileInfo::exists(path() + ".bak"));
}

void GameplayPanelTests::homeGuideLeavesFilesUntouched() {
    GameSaveData saved = m_fixture;
    saved.lastProcessedDay = 16;
    saved.world.lastCompletedDay = 15;
    saved.gameMinutes = 16 * 1440 + 8 * 60;
    saved.economy.coins = 42;
    QVERIFY(SaveManager::save(path(), saved));
    const QByteArray before = readBytes(path());
    const QByteArray backup = readBytes(path() + ".bak");
    MainWindow game;
    game.show();
    game.activateWindow();
    auto *enter = game.findChild<QPushButton *>("enterFarm");
    auto *load = game.findChild<QPushButton *>("loadFarm");
    auto *loadBack = game.findChild<QPushButton *>("loadBack");
    auto *guide = game.findChild<QPushButton *>("homeGuide");
    auto *back = game.findChild<QPushButton *>("guideBack");
    auto *summary = game.findChild<QLabel *>("homeSaveSummary");
    QVERIFY(enter && load && loadBack && guide && back && summary);
    QCOMPARE(enter->text(), QStringLiteral("继续游戏"));
    QVERIFY(!summary->isVisible());
    QTest::mouseClick(load, Qt::LeftButton);
    QVERIFY(summary->isVisible() && loadBack->isVisible());
    QCOMPARE(summary->text(), QStringLiteral("第 1 年 · 秋季第 3 天 · 42 金币"));
    QTest::mouseClick(loadBack, Qt::LeftButton);
    QTRY_VERIFY(load->hasFocus());
    QTest::keyClick(load, Qt::Key_Down);
    QTRY_VERIFY(guide->hasFocus());
    QTest::keyClick(guide, Qt::Key_Space);
    QVERIFY(back->isVisible());
    QTest::keyClick(back, Qt::Key_Escape);
    QVERIFY(enter->isVisible());
    QTest::keyClick(guide, Qt::Key_Escape);
    QTRY_VERIFY(!game.isVisible());
    QCOMPARE(readBytes(path()), before);
    QCOMPARE(readBytes(path() + ".bak"), backup);
}

void GameplayPanelTests::missingSaveAtConfirmationStaysInMenu() {
    QVERIFY(SaveManager::save(path(), m_fixture));
    MainWindow game;
    game.show();
    auto *load = game.findChild<QPushButton *>("loadFarm");
    auto *confirm = game.findChild<QPushButton *>("confirmLoad");
    auto *back = game.findChild<QPushButton *>("loadBack");
    auto *summary = game.findChild<QLabel *>("homeSaveSummary");
    QVERIFY(load && confirm && back && summary);
    QTest::mouseClick(load, Qt::LeftButton);
    QVERIFY(summary->isVisible() && confirm->isVisible() && confirm->isEnabled());
    QVERIFY(QFile::remove(path()));
    QVERIFY(QFile::remove(path() + ".bak"));
    QTest::mouseClick(confirm, Qt::LeftButton);
    QTRY_VERIFY(back->isVisible() && !confirm->isEnabled() && !summary->isVisible());
    QVERIFY(game.close());
    QVERIFY(!QFileInfo::exists(path()));
    QVERIFY(!QFileInfo::exists(path() + ".bak"));
}

void GameplayPanelTests::pauseSaveFailureStaysInFarm() {
    QVERIFY(writeBytes(path(), "{torn"));
    MainWindow game;
    auto *notice = game.findChild<QLabel *>("homeNotice");
    QVERIFY(notice && notice->text().contains(QStringLiteral("无法保存")));
    showGame(game);
    auto *view = game.findChild<QGraphicsView *>();
    QTest::keyClick(view, Qt::Key_Escape);
    auto *leave = game.findChild<QPushButton *>("saveReturnHome");
    QVERIFY(leave && leave->isVisible());
    QTest::mouseClick(leave, Qt::LeftButton);
    QVERIFY(leave->isVisible());
    QVERIFY(game.findChild<QLabel *>("pauseNotice")->text().contains(QStringLiteral("未能保存")));
    QCOMPARE(readBytes(path()), QByteArray("{torn"));
}

void GameplayPanelTests::closeSaveFailure_data() {
    QTest::addColumn<bool>("paused");
    QTest::addColumn<bool>("discard");
    QTest::newRow("stay-playing") << false << false;
    QTest::newRow("stay-paused") << true << false;
    QTest::newRow("discard-playing") << false << true;
    QTest::newRow("discard-paused") << true << true;
}

void GameplayPanelTests::closeSaveFailure() {
    QFETCH(bool, paused);
    QFETCH(bool, discard);
    QVERIFY(SaveManager::save(path(), m_fixture));
    const QByteArray original = readBytes(path());
    MainWindow game;
    showGame(game);
    auto *map = gameMap(game);
    auto *view = game.findChild<QGraphicsView *>();
    auto *resume = game.findChild<QPushButton *>("resumeFarm");
    QVERIFY(map && view && resume);

    if (paused) QTest::keyClick(view, Qt::Key_Escape);
    QCOMPARE(resume->isVisible(), paused);
    const QString backup = path() + ".bak";
    QVERIFY(QFile::remove(backup));
    // A directory in place of the backup makes the atomic write fail even as an administrator.
    QVERIFY(QDir().mkdir(backup));
    QVERIFY(!game.close());
    auto *question = game.findChild<QMessageBox *>("closeSaveFailure");
    QVERIFY(question && question->isVisible());
    QVERIFY(map->isInputBlocked());
    QVERIFY(!game.close());
    QCOMPARE(game.findChildren<QMessageBox *>("closeSaveFailure").size(), 1);
    const int minuteAtPrompt = game.currentGameMinute();
    QTest::qWait(1100);
    QCOMPARE(game.currentGameMinute(), minuteAtPrompt);

    QVERIFY(QDir().rmdir(backup));
    auto *choice = question->findChild<QPushButton *>(discard ? "discardAndQuit" : "keepFarmOpen");
    QVERIFY(choice);
    QTest::mouseClick(choice, Qt::LeftButton);
    QTRY_VERIFY(!QApplication::activeModalWidget());
    QCOMPARE(game.isVisible(), !discard);
    QVERIFY(!QFileInfo::exists(backup)); // Neither decision performs an extra save.
    QCOMPARE(readBytes(path()), original);
    if (discard) return;
    QCOMPARE(resume->isVisible(), paused);
    QCOMPARE(map->isInputBlocked(), paused);
    if (paused) {
        QTest::qWait(1100);
        QCOMPARE(game.currentGameMinute(), minuteAtPrompt);
        QTest::keyClick(resume, Qt::Key_Escape);
        QVERIFY(!map->isInputBlocked());
    }
    QTRY_VERIFY_WITH_TIMEOUT(game.currentGameMinute() != minuteAtPrompt, 2000);
    QVERIFY(game.close());
    GameSaveData last;
    QVERIFY(SaveManager::load(path(), &last));
    QCOMPARE(last.gameMinutes % 60, game.currentGameMinute());
    QVERIFY(SaveManager::load(backup, &last));
}

void GameplayPanelTests::unsupportedLegacyFilesRemainAlongsideNewGame() {
    const QByteArray primary = R"({"schemaVersion":1,"coins":19})";
    const QByteArray backup = R"({"schemaVersion":1,"coins":5})";
    QVERIFY(writeBytes(oldPath(), primary));
    QVERIFY(writeBytes(oldPath() + ".bak", backup));
    MainWindow game;
    showGame(game);
    QVERIFY(game.close());
    GameSaveData fresh;
    QVERIFY(SaveManager::load(path(), &fresh));
    QCOMPARE(fresh.economy.coins, 0);
    QCOMPARE(fresh.economy.seedCounts.value(static_cast<int>(CropType::Wheat)), 6);
    QCOMPARE(readBytes(oldPath()), primary);
    QCOMPARE(readBytes(oldPath() + ".bak"), backup);
    QVERIFY(SaveManager::load(path() + ".bak", &fresh));
}

void GameplayPanelTests::migrateVersionTwo_data() {
    QTest::addColumn<bool>("useBackup");
    QTest::newRow("valid-primary") << false;
    QTest::newRow("damaged-primary-valid-backup") << true;
}

void GameplayPanelTests::migrateVersionTwo() {
    QFETCH(bool, useBackup);
    GameSaveData previous = m_fixture;
    previous.world.crops[0].fertilizerApplied = true;
    previous.world.crops[0].fertilizerBonusPending = true;
    const QString sample = m_directory->filePath("sample.json");
    QVERIFY(SaveManager::save(sample, previous));
    QJsonObject root = QJsonDocument::fromJson(readBytes(sample)).object();
    root["schemaVersion"] = 2;
    QJsonObject economy = root["economy"].toObject();
    economy.remove("fertilizerCount");
    root["economy"] = economy;
    const QByteArray legacy = QJsonDocument(root).toJson();
    const QByteArray primary = useBackup ? QByteArray("{torn") : legacy;
    QVERIFY(writeBytes(oldPath(), primary));
    if (useBackup) {
        QVERIFY(writeBytes(oldPath() + ".bak", legacy));
    }

    MainWindow game;
    showGame(game);
    QVERIFY(game.close());
    GameSaveData fresh;
    QVERIFY(SaveManager::load(path(), &fresh));
    QCOMPARE(fresh.economy.coins, 43);
    QCOMPARE(fresh.economy.fertilizerCount, 0);
    QCOMPARE(fresh.playerPosition, previous.playerPosition);
    QCOMPARE(fresh.world.crops.size(), 1);
    QVERIFY(fresh.world.crops.first().fertilizerApplied);
    QVERIFY(fresh.world.crops.first().fertilizerBonusPending);
    QCOMPARE(readBytes(oldPath()), primary);
    if (useBackup) {
        QCOMPARE(readBytes(oldPath() + ".bak"), legacy);
    }
}

void GameplayPanelTests::invalidPlayerPositionRecoversFromBackup() {
    GameSaveData saved = m_fixture;
    saved.lastProcessedDay = 28;
    saved.world.lastCompletedDay = 27;
    saved.gameMinutes = 28 * 1440 + 8 * 60;
    QVERIFY(SaveManager::save(path(), saved));
    const QByteArray backup = readBytes(path() + ".bak");
    QJsonObject root = QJsonDocument::fromJson(readBytes(path())).object();
    root["playerPosition"] = QJsonObject{{"x", 1000000}, {"y", 0}};
    QJsonObject economy = root["economy"].toObject();
    economy["coins"] = 999;
    root["economy"] = economy;
    QVERIFY(writeBytes(path(), QJsonDocument(root).toJson()));

    MainWindow game;
    game.show();
    auto *summary = game.findChild<QLabel *>("homeSaveSummary");
    auto *notice = game.findChild<QLabel *>("homeNotice");
    auto *load = game.findChild<QPushButton *>("loadFarm");
    auto *loadNotice = game.findChild<QLabel *>("loadNotice");
    auto *confirm = game.findChild<QPushButton *>("confirmLoad");
    QVERIFY(load && summary && loadNotice && confirm);
    QVERIFY(notice && notice->isVisible() && notice->text().contains(QStringLiteral("备份")));
    QTest::mouseClick(load, Qt::LeftButton);
    QVERIFY(summary->isVisible() && confirm->isEnabled());
    QVERIFY(loadNotice->isVisible() && loadNotice->text().contains(QStringLiteral("备份")));
    QCOMPARE(summary->text(), QStringLiteral("第 2 年 · 春季第 1 天 · 43 金币"));
    QTest::mouseClick(confirm, Qt::LeftButton);
    auto *map = gameMap(game);
    QVERIFY(map);
    auto *money = map->window()->findChild<QLabel *>("gameMoney");
    auto *date = map->window()->findChild<QLabel *>("gameDate");
    QVERIFY(money && date);
    QCOMPARE(money->text(), QStringLiteral("43"));
    QCOMPARE(date->text(), QStringLiteral("第 2 年 · 春季 1 日"));
    QVERIFY(game.close());
    QCOMPARE(readBytes(path() + ".bak"), backup);
    GameSaveData recovered;
    QVERIFY(SaveManager::load(path(), &recovered));
    QCOMPARE(recovered.economy.coins, m_fixture.economy.coins);
    QCOMPARE(recovered.playerPosition, m_fixture.playerPosition);
}

void GameplayPanelTests::damagedCurrentFilesRemainUntouched() {
    const QByteArray primary = "{partial";
    const QByteArray backup = R"({"schemaVersion":3})";
    QVERIFY(writeBytes(path(), primary));
    QVERIFY(writeBytes(path() + ".bak", backup));
    MainWindow game;
    game.show();
    auto *summary = game.findChild<QLabel *>("homeSaveSummary");
    auto *notice = game.findChild<QLabel *>("homeNotice");
    QVERIFY(summary && !summary->isVisible());
    QVERIFY(notice && notice->isVisible() && notice->text().contains(QStringLiteral("无法恢复")));
    auto *load = game.findChild<QPushButton *>("loadFarm");
    auto *confirm = game.findChild<QPushButton *>("confirmLoad");
    auto *loadNotice = game.findChild<QLabel *>("loadNotice");
    auto *back = game.findChild<QPushButton *>("loadBack");
    QVERIFY(load && confirm && loadNotice && back);
    QTest::mouseClick(load, Qt::LeftButton);
    QVERIFY(confirm->isVisible() && !confirm->isEnabled() && !summary->isVisible());
    QVERIFY(loadNotice->isVisible() && loadNotice->text().contains(QStringLiteral("无法恢复")));
    QTest::mouseClick(confirm, Qt::LeftButton);
    QVERIFY(back->isVisible());
    QTest::mouseClick(back, Qt::LeftButton);
    showGame(game);
    QVERIFY(game.close());
    QCOMPARE(readBytes(path()), primary);
    QCOMPARE(readBytes(path() + ".bak"), backup);
}

void GameplayPanelTests::buySelectAndUseFertilizer() {
    QVERIFY(SaveManager::save(path(), m_fixture));
    MainWindow game;
    showGame(game);
    auto *map = gameMap(game);
    QVERIFY(map);
    auto *player = map->findChild<ImageMovementWidget *>();
    auto *bar = map->parentWidget()->findChild<ItemBar *>();
    QVERIFY(player && bar);
    QCOMPARE(player->currentTilePosition(), QPoint(33, 18));
    QTRY_VERIFY(QApplication::focusWidget());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    QTRY_VERIFY(panel("inventoryDialog"));
    QTRY_VERIFY(QApplication::focusWidget() &&
                QApplication::focusWidget()->window() == panel("inventoryDialog"));
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    QTRY_VERIFY(!panel("inventoryDialog"));

    QTRY_VERIFY(QApplication::focusWidget());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_F);
    QTRY_VERIFY(panel("shopDialog"));
    auto *buy = panel("shopDialog")->findChild<QPushButton *>("buy_fertilizer_1");
    QVERIFY(buy && buy->isEnabled());
    QTest::mouseClick(buy, Qt::LeftButton);
    QTest::mouseClick(buy, Qt::LeftButton);
    GameSaveData purchased;
    QVERIFY(SaveManager::load(path(), &purchased));
    QCOMPARE(purchased.economy.fertilizerCount, 2);
    QCOMPARE(purchased.economy.coins, 41);
    QTRY_VERIFY(QApplication::focusWidget() &&
                QApplication::focusWidget()->window() == panel("shopDialog"));
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape);
    QTRY_VERIFY(!panel("shopDialog"));

    QTRY_VERIFY(QApplication::focusWidget());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    QTRY_VERIFY(panel("inventoryDialog"));
    auto *bag = panel("inventoryDialog");
    auto *grid=dynamic_cast<SlotGrid *>(bag->findChild<QWidget *>("bagSlots"));
    QVERIFY(grid);
    int fertilizer=-1; for(int i=0;i<7;++i) if(grid->cells()[i].item==StackItem::Fertilizer) fertilizer=i;
    QVERIFY(fertilizer>=0);
    QTest::mouseClick(grid,Qt::LeftButton,{},grid->cellRect(fertilizer).center());
    QTRY_VERIFY(!panel("inventoryDialog"));
    QTRY_VERIFY(!map->isInputBlocked() && QApplication::focusWidget());
    QCOMPARE(player->getCurrentTool().type, ToolType::Fertilizer);
    QCOMPARE(bar->selectedTool(), ToolType::Fertilizer);

    // This item transaction fixture must be standing beside the target field.
    QVERIFY(player->restorePosition(stationPosition(m_field + QPoint(0, 1))));
    QVERIFY(qAbs(player->currentTilePosition().x() - m_field.x()) <= 1);
    QVERIFY(qAbs(player->currentTilePosition().y() - m_field.y()) <= 1);

    const QPoint mapPoint = QPoint(m_field.x() * map->tileWidth() + map->tileWidth() / 2,
                                   m_field.y() * map->tileHeight() + map->tileHeight() / 2) -
                            QPoint(map->offsetX(), map->offsetY());
    auto *view = game.findChild<QGraphicsView *>();
    QWidget *canvas = map->window();
    QVERIFY(canvas && canvas->graphicsProxyWidget());
    const QPoint viewportPoint = view->mapFromScene(canvas->graphicsProxyWidget()->mapToScene(
        map->mapTo(canvas, mapPoint)));
    QSignalSpy changes(map, &MapWidget::worldChanged);
    QSignalSpy feedback(map, &MapWidget::farmingFeedback);
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, viewportPoint);
    QCOMPARE(changes.count(), 1);
    GameSaveData applied;
    QVERIFY(SaveManager::load(path(), &applied));
    QCOMPARE(applied.economy.fertilizerCount, 1);
    QCOMPARE(applied.world.crops.size(), 1);
    QVERIFY(applied.world.crops.first().fertilizerApplied);
    QVERIFY(applied.world.crops.first().fertilizerBonusPending);
    feedback.clear();
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, viewportPoint);
    QCOMPARE(feedback.count(), 1);
    QCOMPARE(changes.count(), 1);
    QVERIFY(SaveManager::load(path(), &applied));
    QCOMPARE(applied.economy.fertilizerCount, 1);
    QVERIFY(applied.world.crops.first().fertilizerBonusPending);
}

void GameplayPanelTests::canRefillsAtTheWell_data() {
    QTest::addColumn<QPoint>("byWell");
    QTest::newRow("home well") << QPoint(31, 14);
    QTest::newRow("east field well") << QPoint(63, 22);
}

void GameplayPanelTests::canRefillsAtTheWell() {
    QFETCH(QPoint, byWell);
    auto fixture = m_fixture;
    const QPoint secondField = m_field - QPoint(1, 0);
    fixture.world.cultivatedLayer[secondField.y()][secondField.x()] = GameConstants::CultivatedTileGid;
    fixture.economy.waterRemaining = 1;
    fixture.playerPosition = stationPosition(m_field);
    QVERIFY(SaveManager::save(path(), fixture));

    MainWindow game;
    showGame(game);
    auto *map = gameMap(game);
    QVERIFY(map);
    auto *bar = map->window()->findChild<ItemBar *>();
    auto *player = map->findChild<ImageMovementWidget *>();
    auto *water = map->window()->findChild<QLabel *>("gameWater");
    auto *status = map->window()->findChild<QLabel *>("farmStatus");
    QVERIFY(bar && player && water && status);
    bar->selectTool(ToolType::WateringCan);
    QCOMPARE(player->getCurrentTool().type, ToolType::WateringCan);
    QCOMPARE(water->text(), QStringLiteral("水壶 1 / 12"));
    QSignalSpy watered(map, &MapWidget::tileWatered);
    QVERIFY(clickMapTile(game, map, m_field));
    QCOMPARE(watered.count(), 1);
    QCOMPARE(water->text(), QStringLiteral("水壶 0 / 12"));
    QVERIFY(clickMapTile(game, map, secondField));
    QCOMPARE(watered.count(), 1);
    QVERIFY(status->isVisible() && status->text().contains(QStringLiteral("水")));
    QVERIFY(!map->worldSnapshot().wateredTiles.contains(secondField));
    QTest::keyClick(player, Qt::Key_F);
    QCOMPARE(water->text(), QStringLiteral("水壶 0 / 12"));

    QVERIFY(player->restorePosition(stationPosition(byWell)));
    QCOMPARE(player->currentTilePosition(), byWell);
    QTest::keyClick(player, Qt::Key_F);
    QCOMPARE(water->text(), QStringLiteral("水壶 12 / 12"));
    QVERIFY(player->restorePosition(stationPosition(m_field)));
    QVERIFY(clickMapTile(game, map, m_field));
    QCOMPARE(watered.count(), 1);
    QCOMPARE(water->text(), QStringLiteral("水壶 12 / 12"));
    QVERIFY(clickMapTile(game, map, secondField));
    QCOMPARE(watered.count(), 2);
    QCOMPARE(water->text(), QStringLiteral("水壶 11 / 12"));
    GameSaveData saved;
    QVERIFY(SaveManager::load(path(), &saved));
    QCOMPARE(saved.economy.waterRemaining, 11);
    QVERIFY(saved.world.wateredTiles.contains(secondField));
    QVERIFY(game.close());
}

void GameplayPanelTests::purchasedToolsSurviveReopening() {
    QVERIFY(SaveManager::save(path(), m_fixture));
    {
        MainWindow game;
        showGame(game);
        auto *map = gameMap(game);
        QVERIFY(map);
        auto *player = map->findChild<ImageMovementWidget *>();
        QVERIFY(player);
        QTest::keyClick(player, Qt::Key_F);
        QTRY_VERIFY(panel("shopDialog"));
        auto *shop = panel("shopDialog");
        for (const char *id : {"upgradeAxe", "upgradeCan"}) {
            auto *upgrade = shop->findChild<QPushButton *>(id);
            QVERIFY(upgrade && upgrade->isEnabled());
            QTest::mouseClick(upgrade, Qt::LeftButton);
            QVERIFY(!upgrade->isEnabled());
        }
        GameSaveData bought;
        QVERIFY(SaveManager::load(path(), &bought));
        QCOMPARE(bought.economy.coins, m_fixture.economy.coins - EconomyService::AxeUpgradePrice - EconomyService::CanUpgradePrice);
        QVERIFY(bought.economy.axeUpgraded && bought.economy.canUpgraded);
        QCOMPARE(bought.economy.waterRemaining, 24);
        shop->close();
        QVERIFY(game.close());
    }
    MainWindow reopened;
    showGame(reopened);
    auto *map = gameMap(reopened);
    QVERIFY(map);
    auto *water = map->window()->findChild<QLabel *>("gameWater");
    auto *bar = map->window()->findChild<ItemBar *>();
    auto *player = map->findChild<ImageMovementWidget *>();
    QVERIFY(bar && player && water);
    QCOMPARE(water->text(), QStringLiteral("水壶 24 / 24"));
    QVERIFY(player->restorePosition(stationPosition({43, 4})));
    bar->selectTool(ToolType::Axe);
    QCOMPARE(player->getCurrentTool().type, ToolType::Axe);
    QCOMPARE(player->getCurrentTool().damage, GameConstants::UpgradedAxeDamage);
    QSignalSpy hits(map, &MapWidget::treeChopped);
    QVERIFY(map->chopTree({43, 3}));
    QVERIFY(map->chopTree({43, 3}));
    QCOMPARE(hits.count(), 2);
    QCOMPARE(hits.at(0).at(0).toBool(), false);
    QCOMPARE(hits.at(1).at(0).toBool(), true);
    GameSaveData chopped;
    QVERIFY(SaveManager::load(path(), &chopped));
    QCOMPARE(chopped.economy.woodCount, 5);
    QVERIFY(reopened.close());
}

void GameplayPanelTests::sellAtMarket() {
    GameSaveData fixture = m_fixture;
    fixture.playerPosition = stationPosition(QPoint(28, 18));
    const int wheat = static_cast<int>(CropType::Wheat);
    const int beet = static_cast<int>(CropType::Beet);
    fixture.economy.inventoryCounts[wheat] = 6;
    fixture.economy.inventoryCounts[beet] = 1;
    fixture.economy.storage.harvestCounts[beet] = 3;
    QVERIFY(SaveManager::save(path(), fixture));
    MainWindow game;
    showGame(game);
    QTRY_VERIFY(QApplication::focusWidget());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_F);
    QTRY_VERIFY(panel("marketDialog"));
    auto *sell = panel("marketDialog")->findChild<QPushButton *>("sellAll");
    auto *sellWheat = panel("marketDialog")->findChild<QPushButton *>("sell_wheat");
    auto *sellBeet = panel("marketDialog")->findChild<QPushButton *>("sell_beet");
    auto *quantity = panel("marketDialog")->findChild<QSpinBox *>("sellQuantity_wheat");
    QVERIFY(sell && sellWheat && sellBeet && quantity);
    GameSaveData sold;
    QCOMPARE(quantity->value(), 1);
    QCOMPARE(quantity->maximum(), 6);
    quantity->setFocus();
    quantity->selectAll();
    QTest::keyClicks(quantity, "4");
    QTest::keyClick(quantity, Qt::Key_Return);
    QCOMPARE(sellWheat->text(), QStringLiteral("卖出 · 20 金币"));
    QVERIFY(SaveManager::load(path(), &sold));
    QCOMPARE(sold.economy.coins, fixture.economy.coins);
    QTest::mouseClick(sellWheat, Qt::LeftButton);
    QVERIFY(SaveManager::load(path(), &sold));
    QCOMPARE(sold.economy.inventoryCounts.value(wheat), 2);
    QCOMPARE(sold.economy.inventoryCounts.value(beet), 1);
    QCOMPARE(sold.economy.coins, fixture.economy.coins + 20);
    QCOMPARE(quantity->maximum(), 2);
    QCOMPARE(quantity->value(), 2);
    QTest::mouseClick(sellBeet, Qt::LeftButton);
    QVERIFY(!sellBeet->isEnabled());
    QTest::mouseClick(sellBeet, Qt::LeftButton);
    QVERIFY(SaveManager::load(path(), &sold));
    QCOMPARE(sold.economy.inventoryCounts.value(wheat), 2);
    QCOMPARE(sold.economy.inventoryCounts.value(beet), 0);
    QCOMPARE(sold.economy.coins, fixture.economy.coins + 24);
    QVERIFY(sell->isEnabled());
    QTest::mouseClick(sell, Qt::LeftButton);
    QVERIFY(SaveManager::load(path(), &sold));
    QCOMPARE(sold.economy.coins, fixture.economy.coins + 34);
    QCOMPARE(sold.economy.inventoryCounts.value(wheat), 0);
    QCOMPARE(sold.economy.storage.harvestCounts.value(beet), 3);
    for (CropType crop : CropCatalog::cropTypes()) {
        const int id = static_cast<int>(crop);
        QCOMPARE(sold.economy.seedCounts.value(id), fixture.economy.seedCounts.value(id));
    }
    QVERIFY(!sellWheat->isEnabled());
    QVERIFY(!sell->isEnabled());
}

void GameplayPanelTests::continueVersionThreeNextToNewFence() {
    GameSaveData before = m_fixture;
    before.playerPosition = stationPosition({28, 14});
    const QString sample = m_directory->filePath("old-fixture.json");
    QVERIFY(SaveManager::save(sample, before));
    QJsonObject legacy = QJsonDocument::fromJson(readBytes(sample)).object();
    legacy["schemaVersion"] = 3;
    QJsonObject assets = legacy["economy"].toObject();
    assets.remove("storage");
    legacy["economy"] = assets;
    const QByteArray bytes = QJsonDocument(legacy).toJson();
    QVERIFY(writeBytes(SaveManager::previousSavePath(), bytes));
    MainWindow game;
    showGame(game);
    auto *map = gameMap(game);
    QVERIFY(map);
    auto *player = map->findChild<ImageMovementWidget *>();
    QVERIFY(player);
    const QPoint tile = player->currentTilePosition();
    QVERIFY(tile != QPoint(28, 14));
    QCOMPARE((tile - QPoint(28, 14)).manhattanLength(), 1);
    QCOMPARE(map->collisionLayer().at(tile.y()).at(tile.x()), 0);
    QVERIFY(game.close());
    GameSaveData after;
    QVERIFY(SaveManager::load(path(), &after));
    QCOMPARE(after.playerPosition, player->absolutePosition());
    QCOMPARE(after.economy.coins, before.economy.coins);
    QCOMPARE(after.economy.storage.fertilizerCount, 0);
    QCOMPARE(readBytes(SaveManager::previousSavePath()), bytes);
}

void GameplayPanelTests::stationInteractionReach_data() {
    QTest::addColumn<QPoint>("outside");
    QTest::addColumn<QPoint>("adjacent");
    QTest::addColumn<QString>("panelName");
    QTest::newRow("bed") << QPoint(26, 9) << QPoint(25, 9) << QString();
    QTest::newRow("market") << QPoint(28, 19) << QPoint(27, 18) << QStringLiteral("marketDialog");
    QTest::newRow("shop") << QPoint(34, 19) << QPoint(34, 18) << QStringLiteral("shopDialog");
    QTest::newRow("storage") << QPoint(31, 18) << QPoint(32, 20) << QStringLiteral("storageDialog");
}

void GameplayPanelTests::stationInteractionReach() {
    QFETCH(QPoint, outside);
    QFETCH(QPoint, adjacent);
    QFETCH(QString, panelName);
    auto fixture = m_fixture;
    fixture.gameMinutes = 22 * 60;
    fixture.playerPosition = stationPosition(outside);
    QVERIFY(SaveManager::save(path(), fixture));
    MainWindow game;
    showGame(game);
    auto *map = gameMap(game);
    QVERIFY(map);
    auto *player = map->findChild<ImageMovementWidget *>();
    QVERIFY(player);
    QCOMPARE(player->currentTilePosition(), outside);
    QTest::keyClick(player, Qt::Key_F);
    QVERIFY(!map->isInputBlocked());
    QCOMPARE(game.currentGameHour(), 22);

    QVERIFY(player->restorePosition(stationPosition(adjacent)));
    QCOMPARE(player->currentTilePosition(), adjacent);
    QTest::keyClick(player, Qt::Key_F);
    QVERIFY(map->isInputBlocked());
    if (panelName.isEmpty()) {
        auto *confirm = game.findChild<QPushButton *>("confirmSleep");
        QVERIFY(confirm && confirm->isVisible());
        QTest::mouseClick(confirm, Qt::LeftButton);
        finishMorning(game);
        QTRY_VERIFY_WITH_TIMEOUT(!map->isInputBlocked(), 3000);
        QCOMPARE(game.currentGameHour(), 6);
    } else {
        QTRY_VERIFY(panel(panelName));
        panel(panelName)->close();
    }
    QVERIFY(game.close());
}

void GameplayPanelTests::fullBackpackAtStorage() {
    const int wheat = static_cast<int>(CropType::Wheat);
    GameSaveData before = m_fixture;
    before.playerPosition = stationPosition({31, 21});
    before.economy.inventoryCounts[wheat] = 11;
    before.economy.storage.harvestCounts[wheat] = 2;
    QVERIFY(SaveManager::save(path(), before));
    MainWindow game;
    showGame(game);
    auto *map = gameMap(game);
    QVERIFY(map);
    auto *player = map->findChild<ImageMovementWidget *>();
    QVERIFY(player);
    QTest::keyClick(player, Qt::Key_F);
    QTRY_VERIFY(panel("storageDialog"));
    auto *dialog = panel("storageDialog");
    auto *all = dialog->findChild<QPushButton *>("withdrawAll");
    auto *one = dialog->findChild<QPushButton *>("withdrawOne");
    QVERIFY(all && one && all->isEnabled() && one->isEnabled());
    QTest::mouseClick(all, Qt::LeftButton);
    const auto labels = dialog->findChildren<QLabel *>();
    QVERIFY(std::any_of(labels.cbegin(), labels.cend(),
                        [](QLabel *label) { return label->text().contains(QStringLiteral("只剩 1 格")); }));
    GameSaveData after;
    QVERIFY(SaveManager::load(path(), &after));
    QCOMPARE(after.economy.inventoryCounts.value(wheat), 11);
    QCOMPARE(after.economy.storage.harvestCounts.value(wheat), 2);
    QTest::mouseClick(one, Qt::LeftButton);
    QVERIFY(SaveManager::load(path(), &after));
    QCOMPARE(after.economy.inventoryCounts.value(wheat), 12);
    QCOMPARE(after.economy.storage.harvestCounts.value(wheat), 1);
    dialog->close();
    QVERIFY(game.close());

    // The market sells only what the player carries, even after a reload.
    after.playerPosition = stationPosition({28,18});
    QVERIFY(SaveManager::save(path(), after));
    MainWindow reopened;
    showGame(reopened);
    auto *marketMap = gameMap(reopened);
    QVERIFY(marketMap);
    auto *seller = marketMap->findChild<ImageMovementWidget *>();
    QVERIFY(seller);
    QTest::keyClick(seller, Qt::Key_F);
    QTRY_VERIFY(panel("marketDialog"));
    auto *sell = panel("marketDialog")->findChild<QPushButton *>("sellAll");
    QVERIFY(sell && sell->isEnabled());
    QTest::mouseClick(sell, Qt::LeftButton);
    QVERIFY(reopened.close());
    QVERIFY(SaveManager::load(path(), &after));
    QCOMPARE(after.economy.inventoryCounts.value(wheat), 0);
    QCOMPARE(after.economy.storage.harvestCounts.value(wheat), 1);
    QCOMPARE(after.economy.coins, before.economy.coins + 60);
}

void GameplayPanelTests::newFarmFinancesItsNextCrop() {
    const QVector<QPoint> field{{11,8}, {12,8}, {13,8}, {11,9}, {12,9}, {13,9}};
    std::unique_ptr<MainWindow> game;
    MapWidget *map = nullptr;
    ItemBar *bar = nullptr;
    ImageMovementWidget *player = nullptr;

    const auto openFarm = [&] {
        game = std::make_unique<MainWindow>();
        showGame(*game);
        map = gameMap(*game);
        if (!map) return false;
        bar = map->window()->findChild<ItemBar *>();
        player = map->findChild<ImageMovementWidget *>();
        return bar && player;
    };
    // Fast-forward only the time of day in the temporary save. Each midnight
    // and every crop/asset change still goes through the real game window.
    const auto reopenAt = [&](int minuteOfDay) {
        if (!game->close()) return false;
        game.reset();
        GameSaveData state;
        if (!SaveManager::load(path(), &state)) return false;
        state.gameMinutes = (state.gameMinutes / 1440) * 1440 + minuteOfDay;
        return SaveManager::save(path(), state) && openFarm();
    };
    const auto wheelTo = [&](ToolType tool) {
        if (tool == ToolType::EmptyHand) {
            QTest::keyClick(player, Qt::Key_0);
            return bar->selectedTool() == tool;
        }
        for (int i = 0; i < ToolbarSlotCount && bar->selectedTool() != tool; ++i) {
            const QPoint pos = bar->rect().center();
            QWheelEvent wheel(pos, bar->mapToGlobal(pos), {}, {0,-120},
                              Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
            QApplication::sendEvent(bar, &wheel);
        }
        return bar->selectedTool() == tool && player->getCurrentTool().type == tool;
    };
    const auto clickField = [&](QPoint tile) {
        // Place this transaction fixture at its field; movement/collision is
        // covered separately. Farm commands still use the real click path.
        if (!player->restorePosition(stationPosition(tile))) return false;
        return clickMapTile(*game, map, tile);
    };
    const auto walkTo = [&](Qt::Key key, int tile) {
        const bool horizontal = key == Qt::Key_A || key == Qt::Key_D;
        QTest::keyPress(player, key);
        const bool arrived = QTest::qWaitFor([&] {
            const QPoint pos = player->currentTilePosition();
            return (horizontal ? pos.x() : pos.y()) == tile;
        }, 4000);
        QTest::keyRelease(player, key);
        return arrived;
    };
    const auto pressGameKey = [](Qt::Key key) {
        // Modal activation is asynchronous on both Cocoa and the offscreen plugin.
        // Deliver the key after Qt has moved keyboard focus into the visible panel.
        QDialog *modal = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        const bool ready = QTest::qWaitFor([&] {
            QWidget *focus = QApplication::focusWidget();
            return focus && (!modal || focus->window() == modal);
        }, 2000);
        if (!ready) {
            qWarning() << "Keyboard focus" << QApplication::focusWidget() << "modal" << modal;
            return false;
        }
        QTest::keyClick(QApplication::focusWidget(), key);
        return true;
    };
    const auto selectFromBag = [&](int, const QString &, ToolType tool) {
        if (!pressGameKey(Qt::Key_Tab) || !QTest::qWaitFor([&]{return panel("inventoryDialog")!=nullptr;},1500)) return false;
        auto *grid=dynamic_cast<SlotGrid *>(panel("inventoryDialog")->findChild<QWidget *>("bagSlots"));
        if(!grid) return false;
        int index=-1; for(int i=0;i<21;++i) if(grid->cells()[i].item==StackItem::fromTool(tool)){index=i;break;}
        if(index<0) return false;
        if(index>=7) {
            QTest::mousePress(grid,Qt::LeftButton,{},grid->cellRect(index).center());
            QTest::mouseMove(grid,grid->cellRect(0).center());
            QTest::mouseRelease(grid,Qt::LeftButton,{},grid->cellRect(0).center());
            index=0;
        }
        QTest::mouseClick(grid,Qt::LeftButton,{},grid->cellRect(index).center());
        return QTest::qWaitFor([&]{return !panel("inventoryDialog") && bar->selectedTool()==tool;},1500);
    };
    QVERIFY(openFarm());
    QVERIFY(wheelTo(ToolType::Hoe));
    for (const auto &tile : field) {
        QVERIFY(clickField(tile));
        QCOMPARE(map->worldSnapshot().cultivatedLayer.at(tile.y()).at(tile.x()), GameConstants::CultivatedTileGid);
    }
    QVERIFY(wheelTo(ToolType::Wheat));
    for (const auto &tile : field) QVERIFY(clickField(tile));
    GameSaveData state;
    QVERIFY(SaveManager::load(path(), &state));
    QCOMPARE(state.economy.seedCounts.value(static_cast<int>(CropType::Wheat)), 0);
    QCOMPARE(state.world.crops.size(), 6);

    for (int day = 0; day < 3; ++day) {
        QVERIFY(wheelTo(ToolType::WateringCan));
        if (day == 2) {
            QVERIFY(player->restorePosition(stationPosition({31, 14})));
            QTest::keyClick(player, Qt::Key_F);
            QVERIFY(SaveManager::load(path(), &state));
            QCOMPARE(state.economy.waterRemaining, 12);
        }
        for (const auto &tile : field) QVERIFY(clickField(tile));
        QCOMPARE(map->worldSnapshot().wateredTiles.size(), 6);
        QVERIFY(reopenAt(1439));
        QTRY_COMPARE_WITH_TIMEOUT(map->worldSnapshot().lastCompletedDay, day, 4000);
        for (const auto &crop : map->worldSnapshot().crops) QCOMPARE(crop.growthDays, day + 1);
    }

    QVERIFY(wheelTo(ToolType::EmptyHand));
    for (const auto &tile : field) QVERIFY(clickField(tile));
    QVERIFY(SaveManager::load(path(), &state));
    QCOMPARE(state.economy.inventoryCounts.value(static_cast<int>(CropType::Wheat)), 6);
    QCOMPARE(state.world.crops.size(), 0);
    QVERIFY(walkTo(Qt::Key_S, 13));
    QVERIFY(walkTo(Qt::Key_D, 24));
    QVERIFY(walkTo(Qt::Key_S, 18));
    // Visit the real chest from the farm, then return through the home screen.
    QVERIFY(walkTo(Qt::Key_D, 30));
    QVERIFY(walkTo(Qt::Key_S, 21));
    QVERIFY(walkTo(Qt::Key_D, 31));
    QVERIFY(pressGameKey(Qt::Key_F));
    QTRY_VERIFY(panel("storageDialog"));
    auto *deposit = panel("storageDialog")->findChild<QPushButton *>("depositAll");
    QVERIFY(deposit && deposit->isEnabled());
    QTest::mouseClick(deposit, Qt::LeftButton);
    const int wheat = static_cast<int>(CropType::Wheat);
    QVERIFY(SaveManager::load(path(), &state));
    QCOMPARE(state.economy.storage.harvestCounts.value(wheat), 6);
    QCOMPARE(state.economy.inventoryCounts.value(wheat), 0);
    QVERIFY(pressGameKey(Qt::Key_Escape));
    QTRY_VERIFY(!panel("storageDialog") && !map->isInputBlocked());
    QVERIFY(pressGameKey(Qt::Key_Escape));
    auto *saveHome = game->findChild<QPushButton *>("saveReturnHome");
    QTRY_VERIFY(saveHome && saveHome->isVisible());
    QTest::mouseClick(saveHome, Qt::LeftButton);
    auto *enter = game->findChild<QPushButton *>("enterFarm");
    QTRY_VERIFY(enter && enter->isVisible());
    QTest::mouseClick(enter, Qt::LeftButton);
    QTRY_VERIFY(!map->isInputBlocked());
    QCOMPARE(player->currentTilePosition(), QPoint(31,21));
    QVERIFY(pressGameKey(Qt::Key_F));
    QTRY_VERIFY(panel("storageDialog"));
    auto *withdraw = panel("storageDialog")->findChild<QPushButton *>("withdrawAll");
    QVERIFY(withdraw && withdraw->isEnabled());
    QTest::mouseClick(withdraw, Qt::LeftButton);
    QVERIFY(SaveManager::load(path(), &state));
    QCOMPARE(state.economy.storage.harvestCounts.value(wheat), 0);
    QCOMPARE(state.economy.inventoryCounts.value(wheat), 6);
    QVERIFY(pressGameKey(Qt::Key_Escape));
    QTRY_VERIFY(!panel("storageDialog"));
    QVERIFY(walkTo(Qt::Key_A, 29)); // Leave enough space for the player's feet to clear the chest.
    QVERIFY(walkTo(Qt::Key_W, 18));
    QVERIFY(walkTo(Qt::Key_A, 28));
    QVERIFY(pressGameKey(Qt::Key_F));
    QTRY_VERIFY(panel("marketDialog"));
    auto *sell = panel("marketDialog")->findChild<QPushButton *>("sellAll");
    QVERIFY(sell && sell->isEnabled());
    QTest::mouseClick(sell, Qt::LeftButton);
    QVERIFY(SaveManager::load(path(), &state));
    QCOMPARE(state.economy.coins, 30);
    QVERIFY(pressGameKey(Qt::Key_Escape));
    QTRY_VERIFY(!panel("marketDialog"));

    QVERIFY(walkTo(Qt::Key_D, 33));
    QVERIFY(pressGameKey(Qt::Key_F));
    QTRY_VERIFY(panel("shopDialog"));
    for (const char *id : {"buy_carrot_1", "buy_fertilizer_1"}) {
        auto *buy = panel("shopDialog")->findChild<QPushButton *>(id);
        QVERIFY(buy && buy->isEnabled());
        QTest::mouseClick(buy, Qt::LeftButton);
    }
    QVERIFY(pressGameKey(Qt::Key_Escape));
    QTRY_VERIFY(!panel("shopDialog"));
    QVERIFY(selectFromBag(1, QStringLiteral("bagSeeds"), ToolType::Carrot));
    QVERIFY(clickField(field.first()));
    QVERIFY(selectFromBag(2, QStringLiteral("bagFertilizer"), ToolType::Fertilizer));
    QVERIFY(clickField(field.at(1))); // Empty cultivated ground must cost nothing.
    QVERIFY(SaveManager::load(path(), &state));
    QCOMPARE(state.economy.fertilizerCount, 1);
    QVERIFY(clickField(field.first()));
    QVERIFY(wheelTo(ToolType::WateringCan));
    QVERIFY(clickField(field.first()));
    QVERIFY(SaveManager::load(path(), &state));
    QCOMPARE(state.economy.coins, 27);
    QCOMPARE(state.economy.fertilizerCount, 0);
    QCOMPARE(state.world.crops.size(), 1);
    QVERIFY(state.world.crops.first().fertilizerBonusPending);

    QVERIFY(reopenAt(22 * 60));
    QVERIFY(walkTo(Qt::Key_S, 13));
    QVERIFY(walkTo(Qt::Key_D, 24));
    QVERIFY(walkTo(Qt::Key_S, 18));
    QVERIFY(walkTo(Qt::Key_D, 26));
    QVERIFY(walkTo(Qt::Key_W, 8));
    QVERIFY(walkTo(Qt::Key_A, 25));
    QVERIFY(pressGameKey(Qt::Key_F));
    auto *confirm = game->findChild<QPushButton *>("confirmSleep");
    QVERIFY(confirm && confirm->isVisible());
    QTest::mouseClick(confirm, Qt::LeftButton);
    QTRY_COMPARE_WITH_TIMEOUT(game->currentGameDay(), 4, 3000);
    finishMorning(*game);
    QTRY_VERIFY_WITH_TIMEOUT(!map->isInputBlocked(), 3000);
    QCOMPARE(game->currentGameHour(), 6);
    QVERIFY(game->close());
    game.reset();
    QVERIFY(openFarm());
    QCOMPARE(game->currentGameDay(), 4);
    QCOMPARE(map->worldSnapshot().crops.size(), 1);
    const auto crop = map->worldSnapshot().crops.first();
    QCOMPARE(crop.type, CropType::Carrot);
    QCOMPARE(crop.growthDays, 2);
    QVERIFY(crop.fertilizerApplied);
    QVERIFY(!crop.fertilizerBonusPending);
    QVERIFY(game->close());
    QVERIFY(SaveManager::load(path(), &state));
    QCOMPARE(state.economy.coins, 27);
    QCOMPARE(state.economy.fertilizerCount, 0);
}

void GameplayPanelTests::inspectCropSellWoodAndContinue() {
    auto farm = m_fixture;
    farm.playerPosition = stationPosition(m_field);
    farm.lastProcessedDay = SeasonCalendar::DaysPerSeason + 1;
    farm.gameMinutes += farm.lastProcessedDay * 1440;
    farm.world.lastCompletedDay = farm.lastProcessedDay - 1;
    auto &carrot = farm.world.crops.first();
    carrot.type = CropType::Carrot;
    carrot.growthDays = 2;
    carrot.offSeasonHalfGrowth = true;
    farm.economy.woodCount = 5;
    farm.economy.bagSlots[10] = {StackItem::Wood, 2};
    farm.economy.bagSlots[11] = {StackItem::Wood, 3};
    farm.economy.storage.woodCount = 7;
    QString error;
    QVERIFY2(SaveManager::save(path(), farm, &error), qPrintable(error));

    MainWindow game;
    game.showFullScreen();
    showGame(game);
    QVERIFY(game.isFullScreen());
    QVERIFY(QTest::qWaitForWindowExposed(&game));
    auto *map = gameMap(game);
    QVERIFY(map);
    auto *player = map->findChild<ImageMovementWidget *>();
    auto *view = game.findChild<QGraphicsView *>();
    QVERIFY(player && view);
    auto *viewport = view->viewport();
    const QPoint field = viewportPointForTile(view, map, m_field);
    QVERIFY(viewport->rect().contains(field));
    // Deliver a movement to the top-level window. Cursor warps alone may not post
    // a movement while Cocoa is switching to a fullscreen Space.
    auto *window = game.windowHandle();
    const QPoint windowPoint = window->mapFromGlobal(viewport->mapToGlobal(field));
    QTest::mouseMove(window, windowPoint - QPoint(48, 0));
    QTest::mouseMove(window, windowPoint);
    QTRY_VERIFY(map->findChild<QLabel *>("fieldCropHint"));
    auto *hint = map->findChild<QLabel *>("fieldCropHint");
    QTRY_VERIFY(hint->isVisible());
    QVERIFY(hint->text().contains(QStringLiteral("胡萝卜")));
    QVERIFY(hint->text().contains(QStringLiteral("2.5")));

    QVERIFY(player->restorePosition(stationPosition({28, 18})));
    QTest::keyClick(player, Qt::Key_F);
    QTRY_VERIFY(panel("marketDialog"));
    QVERIFY(!hint->isVisible());
    auto *quantity = panel("marketDialog")->findChild<QSpinBox *>("sellQuantity_wood");
    auto *sell = panel("marketDialog")->findChild<QPushButton *>("sell_wood");
    QVERIFY(quantity && sell);
    quantity->setValue(4);
    QTest::mouseClick(sell, Qt::LeftButton);
    QCOMPARE(quantity->maximum(), 1);
    GameSaveData sold;
    QVERIFY2(SaveManager::load(path(), &sold, &error), qPrintable(error));
    QCOMPARE(sold.economy.woodCount, 1);
    QCOMPARE(sold.economy.storage.woodCount, 7);
    QCOMPARE(sold.economy.coins, farm.economy.coins + 4);
    QTest::keyClick(quantity, Qt::Key_Escape);
    QTRY_VERIFY(!panel("marketDialog") && !map->isInputBlocked());

    QTest::keyClick(view, Qt::Key_Escape);
    auto *saveHome = game.findChild<QPushButton *>("saveReturnHome");
    QTRY_VERIFY(saveHome && saveHome->isVisible());
    QTest::mouseClick(saveHome, Qt::LeftButton);
    auto *load = game.findChild<QPushButton *>("loadFarm");
    auto *confirm = game.findChild<QPushButton *>("confirmLoad");
    QVERIFY(load && load->isVisible() && confirm);
    QTest::mouseClick(load, Qt::LeftButton);
    auto *summary = game.findChild<QLabel *>("homeSaveSummary");
    QTRY_VERIFY(summary && summary->isVisible());
    QCOMPARE(summary->text(), QStringLiteral("第 1 年 · 夏季第 2 天 · %1 金币").arg(sold.economy.coins));
    QVERIFY(confirm->isVisible() && confirm->isEnabled());
    QTest::mouseClick(confirm, Qt::LeftButton);
    QTRY_VERIFY(!map->isInputBlocked());
    QTest::keyClick(player, Qt::Key_F);
    QTRY_VERIFY(panel("marketDialog"));
    quantity = panel("marketDialog")->findChild<QSpinBox *>("sellQuantity_wood");
    QVERIFY(quantity);
    QCOMPARE(quantity->maximum(), 1);
    QTest::keyClick(quantity, Qt::Key_Escape);
    QTRY_VERIFY(!panel("marketDialog"));
    QVERIFY(game.close());
}

QTEST_MAIN(GameplayPanelTests)
#include "gameplay_panel_tests.moc"
