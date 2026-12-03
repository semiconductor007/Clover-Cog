#ifndef WORLDSTATE_H
#define WORLDSTATE_H

#include "core/gameconstants.h"
#include "map/mapdata.h"
#include "cropdefinition.h"

#include <QHash>
#include <QPoint>
#include <QSet>
#include <QVector>
#include <functional>

struct HarvestResult {
    CropType type = CropType::None;
    int quantity = 0;

    bool isValid() const { return type != CropType::None && quantity > 0; }
};

enum class FertilizeFailure { None, InvalidTile, NoCrop, AlreadyApplied, AlreadyMature };

struct FertilizeResult {
    bool success = false;
    FertilizeFailure failure = FertilizeFailure::None;
};

struct DayAdvanceResult {
    int cropsAdvanced = 0;
    qint64 cropsStalled = 0;
    int soilRecovered = 0;
    int fertilizerBonusesUsed = 0;

    bool changed() const { return cropsAdvanced > 0 || soilRecovered > 0; }
};

struct SavedCropState {
    QPoint tilePos;
    CropType type = CropType::None;
    int plantedDay = 0;
    int growthDays = 0;
    bool fertilizerApplied = false;
    bool fertilizerBonusPending = false;
    bool offSeasonHalfGrowth = false;
};

struct SavedTreeState {
    QPoint anchor;
    int health = 100;
    int stage = 0; // 0 standing, 1 stump, 2 cleared
};

struct CropProgress {
    CropType type = CropType::None;
    int growthDays = 0;
    bool offSeasonHalfGrowth = false;
    bool wateredToday = false;
};

struct TreeChopResult {
    bool success = false;
    QPoint anchor;
    QRect bounds;
    int wood = 0;
    bool felled = false;
    int health = 0;
    int stage = 0;
    int damage = GameConstants::BaseAxeDamage;
};

struct WorldStateSnapshot {
    QVector<QVector<int>> cultivatedLayer;
    QVector<SavedCropState> crops;
    QSet<QPoint> wateredTiles;
    int lastCompletedDay = -1;
    QVector<SavedTreeState> trees;
};

class WorldState {
public:
    void initialize(const MapData &mapData);
    bool isValidTile(const QPoint &tilePos) const;

    const QVector<QVector<int>> &cultivatableLayer() const { return m_cultivatableLayer; }
    const QVector<QVector<int>> &cultivatedLayer() const { return m_cultivatedLayer; }
    const QVector<QVector<int>> &cropLayer() const { return m_cropLayer; }
    const QVector<QVector<int>> &treeLayer() const { return m_treeLayer; }
    const QVector<QVector<int>> &collisionLayer() const { return m_collisionLayer; }

    bool hasTreeAt(const QPoint &tilePos) const;
    bool damageTree(const QPoint &tilePos, int damage);
    TreeChopResult previewTreeChop(const QPoint &tilePos, int damage = GameConstants::BaseAxeDamage) const;
    bool commitTreeChop(const TreeChopResult &preview);
    QRect standingTreeBounds(const QPoint &tilePos) const;
    bool isPathTile(const QPoint &tilePos) const;
    bool isDesignatedField(const QPoint &tilePos) const;
    bool isTileCultivatable(const QPoint &tilePos) const;
    bool cultivate(const QPoint &tilePos);
    bool isPlantable(const QPoint &tilePos) const;
    bool plantSeed(const QPoint &tilePos, CropType cropType, int gameDay);
    bool waterTile(const QPoint &tilePos);
    bool isWatered(const QPoint &tilePos) const;
    CropProgress cropAt(const QPoint &tilePos) const;
    FertilizeResult fertilize(const QPoint &tilePos);
    bool isFertilized(const QPoint &tilePos) const;
    bool hasPendingFertilizerBonus(const QPoint &tilePos) const;
    HarvestResult previewHarvest(const QPoint &tilePos) const;
    HarvestResult harvest(const QPoint &tilePos);
    DayAdvanceResult advanceDay(int completedDay,
                                std::function<int()> randomPercent = {});
    DayAdvanceResult advanceThroughDay(int completedDay);
    QPoint prepareDemoCrops(int gameDay);
    int setDemoCropStage(int stage);
    void shiftDemoCropDates(int days);
    int cropGidAt(const QPoint &tilePos) const;
    int treeGidAt(const QPoint &tilePos) const;
    WorldStateSnapshot snapshot() const;
    bool restore(const WorldStateSnapshot &snapshot);

private:
    struct WholeTree {
        QRect bounds;
        QPoint anchor;
        int health = 100;
        int stage = 0;
    };
    void damageWholeTree(WholeTree &tree, int damage);
    QVector<WholeTree> m_wholeTrees;
    int m_treeFirstGid=335;
    QVector<QVector<int>> m_originalTreeLayer;
    QVector<QVector<int>> m_originalCollisionLayer;
    void rebuildTreeLayers();
    struct TreeState {
        int health = 0;
    };

    void placeSeed(const QPoint &tile, CropType type, int gameDay);

    struct CropState {
        CropType type = CropType::None;
        int plantedDay = 0;
        int growthDays = 0;
        bool fertilizerApplied = false;
        bool fertilizerBonusPending = false;
        bool offSeasonHalfGrowth = false;
    };

    int m_mapWidth = 0;
    int m_mapHeight = 0;
    QRegion m_fieldPlots;
    QVector<QVector<int>> m_pathLayer;
    QVector<QVector<int>> m_cultivatableLayer;
    QVector<QVector<int>> m_cultivatedLayer;
    QVector<QVector<int>> m_cropLayer;
    QVector<QVector<int>> m_treeLayer;
    QVector<QVector<int>> m_collisionLayer;
    QHash<QPoint, TreeState> m_trees;
    QHash<QPoint, CropState> m_crops;
    QSet<QPoint> m_wateredTiles;
    int m_lastCompletedDay = -1;
};

#endif // WORLDSTATE_H
