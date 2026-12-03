#include "worldstate.h"

#include "core/gameconstants.h"

#include <QRandomGenerator>
#include <QtGlobal>
#include <algorithm>
#include <limits>

namespace {

QVector<QVector<int>> normalizedLayer(const QVector<QVector<int>> &source,
                                      int width, int height) {
    QVector<QVector<int>> result(height, QVector<int>(width, 0));
    const int rows = qMin(height, source.size());
    for (int y = 0; y < rows; ++y) {
        const int columns = qMin(width, source.at(y).size());
        for (int x = 0; x < columns; ++x) {
            result[y][x] = source.at(y).at(x);
        }
    }
    return result;
}

bool isPlantableSoilGid(int gid) {
    switch (gid) {
    case 123:
    case 124:
    case 125:
    case 134:
    case GameConstants::CultivatedTileGid:
    case 136:
    case 145:
    case 146:
    case 147:
        return true;
    default:
        return false;
    }
}

} // namespace

void WorldState::initialize(const MapData &mapData) {
    m_mapWidth = qMax(0, mapData.mapWidth);
    m_mapHeight = qMax(0, mapData.mapHeight);
    m_fieldPlots = mapData.fieldPlots;
    m_pathLayer = normalizedLayer(mapData.pathLayer, m_mapWidth, m_mapHeight);
    m_cultivatableLayer = normalizedLayer(mapData.cultivatableLayer,
                                          m_mapWidth, m_mapHeight);
    m_cultivatedLayer = normalizedLayer(mapData.cultivatedLayer,
                                        m_mapWidth, m_mapHeight);
    m_cropLayer = normalizedLayer(mapData.cropLayer, m_mapWidth, m_mapHeight);
    m_collisionLayer = normalizedLayer(mapData.collisionLayer,
                                       m_mapWidth, m_mapHeight);

    m_trees.clear();
    m_crops.clear();
    m_wateredTiles.clear();
    m_lastCompletedDay = -1;

    m_treeLayer = normalizedLayer(mapData.treeLayer, m_mapWidth, m_mapHeight);
    for (int y = 0; y < m_mapHeight; ++y) {
        for (int x = 0; x < m_mapWidth; ++x) {
            const int gid = m_treeLayer.at(y).at(x);
            if (gid == 0) {
                continue;
            }

            const auto property = mapData.tileProperties.constFind(gid);
            if (property != mapData.tileProperties.cend() && !property->interactable) {
                continue;
            }

            TreeState tree;
            tree.health = property == mapData.tileProperties.cend() || property->health <= 0
                              ? GameConstants::DefaultTreeHealth
                              : property->health;
            m_trees.insert(QPoint(x, y), tree);
        }
    }
    m_originalTreeLayer=m_treeLayer;
    m_originalCollisionLayer=m_collisionLayer;
    m_wholeTrees.clear();
    int first=335;
    for(const auto &set:mapData.tilesets)
        if(set.sourcePath.endsWith(QStringLiteral("Trees, stumps and bushes.tsx"))) first=set.firstGid;
    m_treeFirstGid=first;
    // Sprout atlas: small 1x2, medium/fruit 2x2, and large 3x3 trees.
    for(int y=0;y<m_mapHeight;++y) for(int x=0;x<m_mapWidth;++x) {
        const int id=m_treeLayer[y][x]-first;
        const int w=id==0?1:(id==45?3:2), h=id==45?3:2;
        if(id!=0 && id!=1 && id!=3 && id!=5 && id!=7 && id!=9 && id!=45) continue;
        bool matches=x+w<=m_mapWidth && y+h<=m_mapHeight;
        for(int dy=0;matches && dy<h;++dy) for(int dx=0;dx<w;++dx)
            if(m_treeLayer[y+dy][x+dx]!=first+id+dy*12+dx) matches=false;
        if(matches) m_wholeTrees.append({QRect(x,y,w,h),QPoint(x+w/2,y+h-1),100,0});
    }

}

bool WorldState::isValidTile(const QPoint &tilePos) const {
    return tilePos.x() >= 0 && tilePos.x() < m_mapWidth &&
           tilePos.y() >= 0 && tilePos.y() < m_mapHeight;
}

bool WorldState::hasTreeAt(const QPoint &tilePos) const {
    for(const auto &tree:m_wholeTrees)
        if((tree.stage==0 && tree.bounds.contains(tilePos)) || (tree.stage==1 && tree.anchor==tilePos)) return true;
    return m_trees.contains(tilePos);
}

void WorldState::damageWholeTree(WholeTree &tree, int damage) {
    tree.health -= damage;
    if (tree.health <= 0) {
        ++tree.stage;
        tree.health = tree.stage == 1 ? 50 : 0;
    }
    rebuildTreeLayers();
}

bool WorldState::damageTree(const QPoint &tilePos, int damage) {
    if (damage <= 0)
        return false;
    for (auto &tree : m_wholeTrees) {
        if ((tree.stage == 0 && tree.bounds.contains(tilePos)) ||
            (tree.stage == 1 && tree.anchor == tilePos)) {
            damageWholeTree(tree, damage);
            return true;
        }
    }
    auto tree = m_trees.find(tilePos);
    if (tree == m_trees.end()) {
        return false;
    }
    tree->health -= damage;
    if (tree->health <= 0) {
        m_treeLayer[tilePos.y()][tilePos.x()] = 0;
        m_collisionLayer[tilePos.y()][tilePos.x()] = 0;
        m_trees.erase(tree);
    }
    return true;
}

bool WorldState::isPathTile(const QPoint &tilePos) const {
    return isValidTile(tilePos) && m_pathLayer.at(tilePos.y()).at(tilePos.x()) != 0;
}

bool WorldState::isDesignatedField(const QPoint &tilePos) const {
    return isValidTile(tilePos) && m_fieldPlots.contains(tilePos);
}

bool WorldState::isTileCultivatable(const QPoint &tilePos) const {
    return isDesignatedField(tilePos) && !isPathTile(tilePos) &&
           m_collisionLayer.at(tilePos.y()).at(tilePos.x()) == 0 &&
           m_cultivatableLayer.at(tilePos.y()).at(tilePos.x()) ==
               GameConstants::CultivatableGrassGid &&
           m_cultivatedLayer.at(tilePos.y()).at(tilePos.x()) == 0;
}

bool WorldState::cultivate(const QPoint &tilePos) {
    if (!isTileCultivatable(tilePos)) {
        return false;
    }
    m_cultivatedLayer[tilePos.y()][tilePos.x()] = GameConstants::CultivatedTileGid;
    return true;
}

bool WorldState::isPlantable(const QPoint &tilePos) const {
    return isDesignatedField(tilePos) && !isPathTile(tilePos) &&
           m_collisionLayer.at(tilePos.y()).at(tilePos.x()) == 0 &&
           isPlantableSoilGid(m_cultivatedLayer.at(tilePos.y()).at(tilePos.x())) &&
           m_cropLayer.at(tilePos.y()).at(tilePos.x()) == 0;
}

bool WorldState::plantSeed(const QPoint &tilePos, CropType cropType,
                           int gameDay) {
    const CropDefinition &definition = CropCatalog::definition(cropType);
    if (definition.stageGids.isEmpty() || !isPlantable(tilePos) ||
        gameDay <= m_lastCompletedDay || !CropCatalog::canPlantOnDay(cropType, gameDay)) {
        return false;
    }
    placeSeed(tilePos, cropType, gameDay);
    return true;
}

void WorldState::placeSeed(const QPoint &tile, CropType type, int gameDay) {
    m_crops.insert(tile, CropState{type, gameDay, 0});
    m_cropLayer[tile.y()][tile.x()] = CropCatalog::stageGid(type, 0);
}

bool WorldState::waterTile(const QPoint &tilePos) {
    if (!isValidTile(tilePos) ||
        !isPlantableSoilGid(m_cultivatedLayer.at(tilePos.y()).at(tilePos.x()))) {
        return false;
    }
    m_wateredTiles.insert(tilePos);
    return true;
}

bool WorldState::isWatered(const QPoint &tilePos) const {
    return isValidTile(tilePos) && m_wateredTiles.contains(tilePos);
}

CropProgress WorldState::cropAt(const QPoint &tilePos) const {
    const auto crop = m_crops.constFind(tilePos);
    if (crop == m_crops.cend()) return {};
    return {crop->type, crop->growthDays, crop->offSeasonHalfGrowth, isWatered(tilePos)};
}

FertilizeResult WorldState::fertilize(const QPoint &tilePos) {
    if (!isValidTile(tilePos)) return {false, FertilizeFailure::InvalidTile};
    auto it = m_crops.find(tilePos);
    if (it == m_crops.end()) return {false, FertilizeFailure::NoCrop};
    if (it->fertilizerApplied) return {false, FertilizeFailure::AlreadyApplied};
    if (it->growthDays >= CropCatalog::definition(it->type).growthDays)
        return {false, FertilizeFailure::AlreadyMature};
    it->fertilizerApplied = true;
    it->fertilizerBonusPending = true;
    return {true, FertilizeFailure::None};
}

bool WorldState::isFertilized(const QPoint &tilePos) const {
    const auto it = m_crops.constFind(tilePos);
    return it != m_crops.cend() && it->fertilizerApplied;
}

bool WorldState::hasPendingFertilizerBonus(const QPoint &tilePos) const {
    const auto it = m_crops.constFind(tilePos);
    return it != m_crops.cend() && it->fertilizerBonusPending;
}

HarvestResult WorldState::previewHarvest(const QPoint &tilePos) const {
    if (!isValidTile(tilePos)) {
        return {};
    }
    const auto crop = m_crops.constFind(tilePos);
    if (crop == m_crops.cend()) return {};
    const CropType type = crop->type;
    const CropDefinition &definition = CropCatalog::definition(type);
    if (definition.type == CropType::None || definition.growthDays <= 0 ||
        crop->growthDays < definition.growthDays) {
        return {};
    }
    return {type, definition.harvestYield};
}

HarvestResult WorldState::harvest(const QPoint &tilePos) {
    const HarvestResult result = previewHarvest(tilePos);
    if (!result.isValid()) {
        return {};
    }
    m_cropLayer[tilePos.y()][tilePos.x()] = 0;
    m_crops.remove(tilePos);
    return result;
}

DayAdvanceResult WorldState::advanceDay(int completedDay,
                                        std::function<int()> randomPercent) {
    DayAdvanceResult result;
    if (completedDay <= m_lastCompletedDay) {
        return result;
    }
    m_lastCompletedDay = completedDay;

    const Season season = SeasonCalendar::dateForDay(completedDay).season;
    for (auto it = m_crops.begin(); it != m_crops.end(); ++it) {
        const QPoint tilePos = it.key();
        CropState &crop = it.value();
        const CropDefinition &definition = CropCatalog::definition(crop.type);
        if (!isValidTile(tilePos) || definition.stageGids.isEmpty() ||
            definition.growthDays <= 0 || crop.growthDays >= definition.growthDays ||
            crop.plantedDay > completedDay) {
            continue;
        }
        if (!m_wateredTiles.contains(tilePos)) {
            ++result.cropsStalled;
            continue;
        }

        ++result.cropsAdvanced;
        if (!CropCatalog::canPlant(crop.type, season)) {
            // Only watered days count. Keep a remainder even across a dry day or season change.
            crop.offSeasonHalfGrowth = !crop.offSeasonHalfGrowth;
            if (crop.offSeasonHalfGrowth)
                continue;
        }

        const int bonus = crop.fertilizerBonusPending ? 1 : 0;
        crop.growthDays = qMin(crop.growthDays + 1 + bonus, definition.growthDays);
        if (crop.fertilizerBonusPending) {
            crop.fertilizerBonusPending = false;
            ++result.fertilizerBonusesUsed;
        }
        if (crop.growthDays == definition.growthDays)
            crop.offSeasonHalfGrowth = false;
        m_cropLayer[tilePos.y()][tilePos.x()] =
            CropCatalog::stageGid(crop.type, crop.growthDays);
    }

    if (!randomPercent) {
        randomPercent = []() {
            return QRandomGenerator::global()->bounded(100);
        };
    }
    for (int y = 0; y < m_mapHeight; ++y) {
        for (int x = 0; x < m_mapWidth; ++x) {
            const QPoint tilePos(x, y);
            int &soilGid = m_cultivatedLayer[y][x];
            if (!isPlantableSoilGid(soilGid)) {
                continue;
            }
            if (!m_crops.contains(tilePos) &&
                qBound(0, randomPercent(), 99) <
                    GameConstants::EmptySoilRecoveryPercent) {
                soilGid = 0;
                ++result.soilRecovered;
            }
        }
    }
    m_wateredTiles.clear();
    return result;
}

DayAdvanceResult WorldState::advanceThroughDay(int completedDay) {
    if (qint64(completedDay) <= qint64(m_lastCompletedDay) + 1)
        return advanceDay(completedDay);

    // Match daily settlement, including the original random rolls for empty soil.
    // After the first day's watering, only empty soil can still change by itself.
    int emptySoil = 0;
    for (int y = 0; y < m_mapHeight; ++y) {
        for (int x = 0; x < m_mapWidth; ++x) {
            if (isPlantableSoilGid(m_cultivatedLayer[y][x]) && !m_crops.contains({x, y}))
                ++emptySoil;
        }
    }
    DayAdvanceResult total;
    do {
        const auto day = advanceDay(m_lastCompletedDay + 1);
        total.cropsAdvanced += day.cropsAdvanced;
        total.cropsStalled += day.cropsStalled;
        total.soilRecovered += day.soilRecovered;
        total.fertilizerBonusesUsed += day.fertilizerBonusesUsed;
        emptySoil -= day.soilRecovered;
    } while (m_lastCompletedDay < completedDay && emptySoil > 0 &&
             GameConstants::EmptySoilRecoveryPercent > 0);

    if (m_lastCompletedDay < completedDay) {
        // With no water and no soil left to recover, every remaining date has
        // exactly the same farm state. Count the dry days without replaying frames.
        for (const auto &crop : m_crops) {
            if (crop.growthDays >= CropCatalog::definition(crop.type).growthDays)
                continue;
            const qint64 firstDryDay = qMax(qint64(m_lastCompletedDay) + 1, qint64(crop.plantedDay));
            total.cropsStalled += qMax(qint64(0), qint64(completedDay) - firstDryDay + 1);
        }
        m_lastCompletedDay = completedDay;
    }
    return total;
}

QPoint WorldState::prepareDemoCrops(int gameDay) {
    if (!m_crops.isEmpty() || gameDay <= m_lastCompletedDay) return {-1, -1};
    const auto types = CropCatalog::cropTypes();
    const int count = int(types.size());
    for (int y = 0; y + 2 < m_mapHeight; ++y) {
        for (int x = 0; x + count <= m_mapWidth; ++x) {
            // Leave space below the display row for the player's sprite.
            const QPoint stand(x + (count - 1) / 2, y + 2);
            if (m_collisionLayer[stand.y()][stand.x()] || hasTreeAt(stand)) continue;
            int free = 0;
            while (free < count) {
                const QPoint tile(x + free, y);
                if ((!isTileCultivatable(tile) && !isPlantable(tile)) || hasTreeAt(tile)) break;
                ++free;
            }
            if (free != count) continue;
            for (int i = 0; i < count; ++i) {
                const QPoint tile(x + i, y);
                cultivate(tile);
                // The isolated demo exhibits all four types together in any season.
                placeSeed(tile, types[i], gameDay);
            }
            return stand;
        }
    }
    return {-1, -1};
}

int WorldState::setDemoCropStage(int stage) {
    constexpr int lastStage = 3;
    if (stage < 0 || stage > lastStage) return 0;
    for (auto it = m_crops.begin(); it != m_crops.end(); ++it) {
        auto &crop = it.value();
        const int maturity = CropCatalog::definition(crop.type).growthDays;
        // stageGid rounds down. Round up here to reach the chosen visible frame.
        const int days = (stage * maturity + lastStage - 1) / lastStage;
        if (days > crop.growthDays || stage == lastStage) crop.fertilizerBonusPending = false;
        crop.growthDays = days;
        crop.offSeasonHalfGrowth = false;
        m_cropLayer[it.key().y()][it.key().x()] = CropCatalog::stageGid(crop.type, days);
    }
    return int(m_crops.size());
}

void WorldState::shiftDemoCropDates(int days) {
    if (days <= 0) return;
    const int limit = std::numeric_limits<int>::max() - days;
    if (m_lastCompletedDay > limit ||
        std::any_of(m_crops.cbegin(), m_crops.cend(), [limit](const CropState &crop) {
            return crop.plantedDay > limit;
        })) return;
    m_lastCompletedDay += days;
    for (auto &crop : m_crops) crop.plantedDay += days;
}

int WorldState::cropGidAt(const QPoint &tilePos) const {
    if (!isValidTile(tilePos)) {
        return 0;
    }
    return m_cropLayer.at(tilePos.y()).at(tilePos.x());
}

int WorldState::treeGidAt(const QPoint &tilePos) const {
    if (!isValidTile(tilePos)) {
        return 0;
    }
    return m_treeLayer.at(tilePos.y()).at(tilePos.x());
}

WorldStateSnapshot WorldState::snapshot() const {
    WorldStateSnapshot result;
    for(const auto &tree:m_wholeTrees) result.trees.append({tree.anchor,tree.health,tree.stage});
    result.cultivatedLayer = m_cultivatedLayer;
    result.wateredTiles = m_wateredTiles;
    result.lastCompletedDay = m_lastCompletedDay;
    result.crops.reserve(m_crops.size());
    for (auto it = m_crops.cbegin(); it != m_crops.cend(); ++it) {
        result.crops.append(
            {it.key(), it->type, it->plantedDay, it->growthDays,
             it->fertilizerApplied, it->fertilizerBonusPending, it->offSeasonHalfGrowth});
    }
    return result;
}

bool WorldState::restore(const WorldStateSnapshot &snapshot) {
    if (snapshot.cultivatedLayer.size() != m_mapHeight ||
        snapshot.lastCompletedDay < -1) {
        return false;
    }
    for (const QVector<int> &row : snapshot.cultivatedLayer) {
        if (row.size() != m_mapWidth) {
            return false;
        }
        for (int gid : row) {
            if (gid != 0 && !isPlantableSoilGid(gid)) {
                return false;
            }
        }
    }

    QHash<QPoint, CropState> restoredCrops;
    QVector<QVector<int>> restoredCropLayer(
        m_mapHeight, QVector<int>(m_mapWidth, 0));
    for (const SavedCropState &savedCrop : snapshot.crops) {
        const CropDefinition &definition =
            CropCatalog::definition(savedCrop.type);
        if (!isValidTile(savedCrop.tilePos) || definition.stageGids.isEmpty() ||
            definition.growthDays <= 0 ||
            savedCrop.plantedDay < 0 || savedCrop.growthDays < 0 ||
            savedCrop.growthDays > definition.growthDays ||
            (savedCrop.fertilizerBonusPending &&
             (!savedCrop.fertilizerApplied || savedCrop.growthDays >= definition.growthDays)) ||
            (savedCrop.offSeasonHalfGrowth &&
             (savedCrop.growthDays == definition.growthDays ||
              definition.plantingSeasons == SeasonCalendar::AllSeasons ||
              savedCrop.plantedDay > snapshot.lastCompletedDay)) ||
            restoredCrops.contains(savedCrop.tilePos) ||
            !isPlantableSoilGid(
                snapshot.cultivatedLayer.at(savedCrop.tilePos.y())
                    .at(savedCrop.tilePos.x()))) {
            return false;
        }
        restoredCropLayer[savedCrop.tilePos.y()][savedCrop.tilePos.x()] =
            CropCatalog::stageGid(savedCrop.type, savedCrop.growthDays);
        restoredCrops.insert(savedCrop.tilePos,
                             CropState{savedCrop.type, savedCrop.plantedDay,
                                       savedCrop.growthDays, savedCrop.fertilizerApplied,
                                       savedCrop.fertilizerBonusPending, savedCrop.offSeasonHalfGrowth});
    }

    for (const QPoint &tilePos : snapshot.wateredTiles) {
        if (!isValidTile(tilePos) ||
            !isPlantableSoilGid(
                snapshot.cultivatedLayer.at(tilePos.y()).at(tilePos.x()))) {
            return false;
        }
    }

    auto trees=m_wholeTrees;
    for(auto &tree:trees) {tree.health=100;tree.stage=0;}
    QSet<QPoint> seen;
    for(const auto &saved:snapshot.trees) {
        if(seen.contains(saved.anchor) || saved.stage<0 || saved.stage>2 ||
            (saved.stage==2 ? saved.health!=0 : (saved.health<=0 || saved.health>(saved.stage==0?100:50)))) return false;
        seen.insert(saved.anchor);
        auto found=std::find_if(trees.begin(),trees.end(),[&](const auto &t){return t.anchor==saved.anchor;});
        if(found==trees.end()) return false;
        found->health=saved.health;found->stage=saved.stage;
    }
    m_wholeTrees=trees; rebuildTreeLayers();
    m_cultivatedLayer = snapshot.cultivatedLayer;
    m_cropLayer = restoredCropLayer;
    m_crops = restoredCrops;
    m_wateredTiles = snapshot.wateredTiles;
    m_lastCompletedDay = snapshot.lastCompletedDay;
    return true;
}

QRect WorldState::standingTreeBounds(const QPoint &tile) const {
    for(const auto &tree:m_wholeTrees)
        if((tree.stage==0 && tree.bounds.contains(tile)) || (tree.stage==1 && tree.anchor==tile)) return tree.bounds;
    return {};
}

TreeChopResult WorldState::previewTreeChop(const QPoint &tile, int damage) const {
    if (damage != GameConstants::BaseAxeDamage && damage != GameConstants::UpgradedAxeDamage)
        return {};
    for (const auto &tree : m_wholeTrees) {
        // Only the bottom/trunk row can be hit, not a distant crown.
        if (tree.stage == 2 || tile.y() != tree.anchor.y() ||
            (tree.stage == 0 ? !tree.bounds.contains(tile) : tree.anchor != tile))
            continue;
        const bool finishingHit = tree.health <= damage;
        const int wood = finishingHit ? (tree.stage == 0 ? 5 : 2) : 0;
        return {true, tree.anchor, tree.bounds, wood, finishingHit && tree.stage == 0,
                tree.health, tree.stage, damage};
    }
    return {};
}

bool WorldState::commitTreeChop(const TreeChopResult &preview) {
    if (!preview.success)
        return false;
    const auto current = previewTreeChop(preview.anchor, preview.damage);
    if (!current.success || current.health != preview.health || current.stage != preview.stage ||
        current.wood != preview.wood || current.felled != preview.felled)
        return false;
    for (auto &tree : m_wholeTrees) {
        if (tree.anchor == current.anchor) {
            damageWholeTree(tree, current.damage);
            return true;
        }
    }
    return false;
}

void WorldState::rebuildTreeLayers() {
    m_treeLayer=m_originalTreeLayer; m_collisionLayer=m_originalCollisionLayer;
    for(const auto &tree:m_wholeTrees) {
        if(tree.stage==0) continue;
        for(int y=tree.bounds.top();y<=tree.bounds.bottom();++y)
            for(int x=tree.bounds.left();x<=tree.bounds.right();++x) {
                m_treeLayer[y][x]=0; m_collisionLayer[y][x]=0; m_trees.remove({x,y});
            }
        if(tree.stage==1) {
            // Existing standalone stump in the Sprout atlas (local id 74).
            m_treeLayer[tree.anchor.y()][tree.anchor.x()]=m_treeFirstGid+74;
            m_collisionLayer[tree.anchor.y()][tree.anchor.x()]=1;
        }
    }
}
