/*
 * This file is part of the random scenario generator for Disciples 2.
 * (https://github.com/VladimirMakeev/D2RSG)
 * Copyright (C) 2023 Vladimir Makeev.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "mapgenerator.h"
#include "containers.h"
#include "diplomacy.h"
#include "event.h"
#include "eventinfo.h"
#include "fog.h"
#include "image.h"
#include "knownspells.h"
#include "location.h"
#include "maptemplate.h"
#include "player.h"
#include "playerbuildings.h"
#include "road.h"
#include "scenarioinfo.h"
#include "scenariovariables.h"
#include "subrace.h"
#include "stacktemplate.h"
#include "texts.h"
#include "unitpicker.h"
#include <cassert>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>

namespace rsg {

PlayerSubraceIdPair MapGenerator::createPlayer(RaceType race)
{
    auto playerId{createId(CMidgardID::Type::Player)};

    auto player{std::make_unique<Player>(playerId)};
    player->setRace(getGameInfo()->getRaceInfo(race).getRaceId());
    player->setLord(getLordId(race));

    if (race != RaceType::Neutral) {
        const auto& settings{mapGenOptions.mapTemplate->settings};

        Currency& bank{player->getBank()};
        bank.set(ResourceType::Gold, settings.startingGold);
        bank.set(map->getNativeResource(race), settings.startingNativeMana);
    }

    // Create fog, knownSpells and buildings.
    // They are necessary for each player
    auto fogId{createId(CMidgardID::Type::Fog)};
    player->setFogId(fogId);
    insertObject(std::make_unique<Fog>(fogId));

    auto buildingsId{createId(CMidgardID::Type::PlayerBuildings)};
    player->setBuildingsId(buildingsId);
    insertObject(std::make_unique<PlayerBuildings>(buildingsId));

    auto spellsId{createId(CMidgardID::Type::PlayerKnownSpells)};
    player->setSpellsId(spellsId);
    insertObject(std::make_unique<KnownSpells>(spellsId));

    insertObject(std::move(player));

    // Search for subrace in cache
    auto subraceType{map->getSubRaceType(race)};
    CMidgardID subraceId = map->getNeutralSubraceId(subraceType);
    if (subraceId == emptyId) {
        auto cacheIt = subraceCache.find(subraceType);
        if (cacheIt != subraceCache.end()) {
            subraceId = cacheIt->second;
        }
    }
    if (subraceId == emptyId) {
        subraceId = createId(CMidgardID::Type::SubRace);
        auto subrace = std::make_unique<SubRace>(subraceId);
        subrace->setPlayerId(playerId);
        subrace->setType(subraceType);
        subrace->setBanner(map->getSubRaceBanner(subraceType));
        insertObject(std::move(subrace));

        subraceCache[subraceType] = subraceId;
        map->registerNeutralSubrace(subraceType, subraceId);
    }

    PlayerSubraceIdPair pair{playerId, subraceId};

    auto it{raceToPlayers.find(race)};
    if (it == raceToPlayers.end()) {
        raceToPlayers[race] = pair;
    }

    return pair;
}

MapPtr MapGenerator::generate()
{
    map = std::make_unique<Map>();

    addHeaderInfo();
    initTiles();

    // Create neutral player first
    auto playerSubraceIds{createPlayer(RaceType::Neutral)};
    neutralPlayerId = playerSubraceIds.first;
    neutralSubraceId = playerSubraceIds.second;

    generateZones();
    // Clear map so that all tiles are unguarded
    map->calculateGuardingCreaturePositions();
    if (!fillZones()) {
        return nullptr;
    }

    setupDiplomacy();
    addScenarioVariables();
    createStackTemplates();
    createEvents();

    return std::move(map);
}

void MapGenerator::addHeaderInfo()
{
    map->name = mapGenOptions.name;
    map->description = mapGenOptions.description;
    map->size = mapGenOptions.size;

    ScenarioInfo* info = map->getScenarioInfo();
    rsg::MapTemplateSettings settings = mapGenOptions.mapTemplate->settings;

    info->setBriefing(map->description);
    // Assume these identifiers exist, they are default texts used by Scenario Editor
    // They are also less than 255 characters long, no truncation needed.
    // 'No scenario objective defined'
    info->setObjectives(getGameInfo()->getEditorInterfaceText(CMidgardID("X005TA0777")));
    // 'Congratulations! You have successfully completed the quest.'
    info->setWinMessage(getGameInfo()->getEditorInterfaceText(CMidgardID("X005TA0778")));
    // 'You have been defeated, the objective was completed by the enemy.'
    info->setLoseMessage(getGameInfo()->getEditorInterfaceText(CMidgardID("X005TA0779")));
    info->setSeed(static_cast<std::uint32_t>(randomSeed));
    info->setMaxUnit(settings.maxUnit);
    info->setMaxSpell(settings.maxSpell);
    info->setMaxLeader(settings.maxLeader);
    info->setMaxCity(settings.maxCity);
    info->setStartingLevel(settings.startingLevel);
}

void MapGenerator::initTiles()
{
    map->initTerrain(); // TODO

    const auto total{map->size * map->size};
    tiles.resize(total);
    zoneColoring.resize(total);
}

void MapGenerator::generateZones()
{
    auto tmpl = mapGenOptions.mapTemplate;

    zones.clear();

    for (const auto& pair : tmpl->contents.zones) {
        const auto& options{pair.second};

        auto zone = std::make_shared<TemplateZone>(this);
        zone->setOptions(*options);

        zones[zone->id] = zone;
    }

    ZonePlacer placer(this);
    placer.placeZones(&randomGenerator);
    placer.assignZones();

    if (isDebugMode()) {
        std::cout << "Zones generated successfully\n";
    }
}

bool MapGenerator::fillZones()
{
    if (isDebugMode()) {
        std::cout << "Started filling zones\n";
    }

    std::size_t raceIndex{};

    // Create players, assign player id to each starting zone
    for (auto& it : zones) {
        auto& zone{it.second};

        if (zone->type == TemplateZoneType::PlayerStart
            || zone->type == TemplateZoneType::AiStart) {
            auto playerSubraceIds{createPlayer(zone->playerRace)};
            zone->setOwner(playerSubraceIds.first);
        }
    }

    createCustomSubraces(); 

    for (auto& it : zones) {
        it.second->initTowns();
    }

    // Make sure there are some free tiles in the zone
    for (auto& it : zones) {
        it.second->initFreeTiles();
    }

    for (auto& it : zones) {
        it.second->createBorder();
    }

    if (!createDirectConnections()) {
        return false;
    }

    for (auto& it : zones) {
        it.second->fill();
    }

    constexpr bool debugObstacles{false};

    if constexpr (debugObstacles) {
        debugTiles("before createObstacles.png");
    }

    // TODO: this is tightenObstacles() actually
    createObstacles();

    if constexpr (debugObstacles) {
        debugTiles("after createObstacles.png");
    }

    // TODO: this should be done not for each zone,
    // but as a loop through all possible tiles.
    // In this case mountains on zone boundaries can be made bigger.
    // Place actual obstacles matching zone terrain
    for (auto& it : zones) {
        it.second->createObstacles();
    }

    if constexpr (debugObstacles) {
        debugTiles("after createObstacles in zones.png");
    }

    for (auto& it : zones) {
        it.second->connectRoads();
    }

    for (auto& it : zones) {
        it.second->assignOrderTargets();
    }

    createRoads();

    for (auto& it : zones) {
        if (it.second->fillType != TemplateZoneFillType::None) {
            it.second->protectRoadTiles();
        }
    }

    for (auto& it : zones) {
        if (it.second->fillType != TemplateZoneFillType::None) {
            it.second->applyFill();
        }
    }

    return true;
}

void MapGenerator::setupDiplomacy()
{
    std::vector<RaceType> races;
    map->visit(CMidgardID::Type::Player, [this, &races](const ScenarioObject* object) {
        auto player{dynamic_cast<const Player*>(object)};
        assert(player);

        races.push_back(getRaceType(player->getRace()));
    });

    const auto& customRelations{mapGenOptions.mapTemplate->contents.diplomacy.relations};
    const GameInfo* info{getGameInfo()};
    Diplomacy* diplomacy{map->getDiplomacy()};

    for (std::size_t i = 0; i < races.size(); ++i) {
        const RaceInfo& raceA{info->getRaceInfo(races[i])};
        const RaceType raceTypeA{raceA.getRaceType()};

        for (std::size_t j = i + 1; j < races.size(); ++j) {
            const RaceInfo& raceB{info->getRaceInfo(races[j])};
            const RaceType raceTypeB{raceB.getRaceType()};

            const auto sameRaces = [raceTypeA, raceTypeB](const auto& relation) {
                return (relation.raceA == raceTypeA && relation.raceB == raceTypeB)
                       || (relation.raceA == raceTypeB && relation.raceB == raceTypeA);
            };

            auto it{std::find_if(customRelations.cbegin(), customRelations.cend(), sameRaces)};
            if (it != customRelations.cend()) {
                diplomacy->add(it->raceA, it->raceB, it->relation, it->alliance, it->alwaysAtWar,
                               it->permanentAlliance);
            } else {
                diplomacy->add(raceTypeA, raceTypeB, 0u);
            }
        }
    }
}

void MapGenerator::addScenarioVariables()
{
    const auto& customScenarioVariables{
        mapGenOptions.mapTemplate->contents.scenarioVariables.scenarioVariables};
    auto scenarioVariables = map->getScenarioVariables();
    for (std::size_t i = 0; i < customScenarioVariables.size(); ++i) {
        scenarioVariables->add(
            customScenarioVariables[i].name, 
            customScenarioVariables[i].value
        );
    }
}

bool MapGenerator::createDirectConnections()
{
    std::set<Position> usedConnectionTiles;
    std::map<std::pair<TemplateZoneId, TemplateZoneId>, int> connectionLocCounters;

    for (auto& connection : mapGenOptions.mapTemplate->contents.connections) {
        auto zoneA{zones[connection.zoneFrom]};
        auto zoneB{zones[connection.zoneTo]};

        if (isDebugMode()) {
            std::cout << "Connection: " << zoneA->id << " and " << zoneB->id << " | width "
                      << connection.size << " | distance " << connection.distance << "\n";
        }

        const auto zoneBId{zoneB->id};
        Position guardPos{-1, -1};

        std::set<Position> forbidden;
        if (connection.distance > 0) {
            for (const auto& tile : usedConnectionTiles) {
                for (int dx = -connection.distance; dx <= connection.distance; ++dx) {
                    int limitY = connection.distance - std::abs(dx);
                    for (int dy = -limitY; dy <= limitY; ++dy) {
                        Position neighbor = tile + Position{dx, dy};
                        if (map->isInTheMap(neighbor)) {
                            forbidden.insert(neighbor);
                        }
                    }
                }
            }
        }

        std::vector<Position> middleTiles{};
        for (auto& tile : zoneA->getTileInfo()) {
            if (isUsed(tile))
                continue;

            if (connection.distance > 0 && forbidden.count(tile))
                continue;

            bool hasNeighborInB = false;
            const Position dirs[] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
            for (const auto& d : dirs) {
                Position neighbor = tile + d;
                if (map->isInTheMap(neighbor) && getZoneId(neighbor) == zoneBId
                    && (connection.distance == 0 || !forbidden.count(neighbor))) {
                    hasNeighborInB = true;
                    break;
                }
            }
            if (hasNeighborInB) {
                middleTiles.push_back(tile);
            }
        }

        if (middleTiles.empty()) {
            if (connection.required) {
                if (isDebugMode()) {
                    std::cout << "Required connection failed: no shared border between zones "
                              << zoneA->id << " & " << zoneB->id << '\n';
                }
                return false;
            } else {
                if (isDebugMode()) {
                    std::cout << "Optional connection skipped: no shared border between zones "
                              << zoneA->id << " & " << zoneB->id << '\n';
                }
                continue;
            }
        }

        const auto tilesCount{middleTiles.size()};
        auto middleTile{std::accumulate(middleTiles.begin(), middleTiles.end(), Position(0, 0))};
        middleTile /= tilesCount;

        std::sort(middleTiles.begin(), middleTiles.end(),
                  [&middleTile](const Position& a, Position& b) {
                      return a.mahnattanDistance(middleTile) < b.mahnattanDistance(middleTile);
                  });

        const auto removeCount{tilesCount / 4};
        middleTiles.erase(middleTiles.end() - removeCount, middleTiles.end());
        middleTiles.erase(middleTiles.begin(), middleTiles.begin() + removeCount);

        randomShuffle(middleTiles, randomGenerator);

        bool connectionMade = false;

        for (auto& tile : middleTiles) {
            guardPos = tile;
            if (!guardPos.isValid())
                continue;

            // size == 0
            if (connection.size == 0) {
                if (connection.distance > 0 && forbidden.count(guardPos))
                    continue;

                if (isUsed(guardPos) || isRoad(guardPos) || usedConnectionTiles.count(guardPos))
                    continue;

                connectionMade = true;
                {
                    auto key = std::make_pair(connection.zoneFrom, connection.zoneTo);
                    const int counter = ++connectionLocCounters[key];
                    std::string locUid = "LOC_ZONES_" + std::to_string(connection.zoneFrom) + "_"
                                         + std::to_string(connection.zoneTo) + "_CONN_"
                                         + std::to_string(counter);
                    createLocation(locUid, guardPos, LocationSize::x1);
                }
                break;
            }

            // size >= 2
            if (connection.size >= 2) {
                int half = connection.size / 2;
                Position base = guardPos - Position{half, half};
                std::set<Position> squareCells;
                for (int dx = 0; dx < connection.size; ++dx) {
                    for (int dy = 0; dy < connection.size; ++dy) {
                        Position cell = base + Position{dx, dy};
                        if (map->isInTheMap(cell)) {
                            if (getZoneId(cell) == zoneA->id || getZoneId(cell) == zoneB->id) {
                                squareCells.insert(cell);
                            }
                        }
                    }
                }

                bool cellUsed = false;
                for (const auto& cell : squareCells) {
                    if (isUsed(cell) || isRoad(cell) || usedConnectionTiles.count(cell)) {
                        cellUsed = true;
                        break;
                    }
                }
                if (cellUsed) {
                    continue;
                }

                if (connection.distance > 0) {
                    bool blocked = false;
                    for (const auto& cell : squareCells) {
                        if (forbidden.count(cell)) {
                            blocked = true;
                            break;
                        }
                    }
                    if (blocked)
                        continue;
                }

                for (const auto& cell : squareCells) {
                    setOccupied(cell, TileType::Free);
                    if (getZoneId(cell) == zoneA->id || getZoneId(cell) == zoneB->id) {
                        zoneA->connectWithCenter(cell, true, true);
                        zoneB->connectWithCenter(cell, true, true);
                        zoneA->addRoadNode(cell);
                        zoneB->addRoadNode(cell);
                        zoneA->addMaskedTile(cell);
                        zoneB->addMaskedTile(cell);
                        zoneA->addFreePath(cell);
                        zoneB->addFreePath(cell);
                    }
                    usedConnectionTiles.insert(cell);
                }

                zoneA->connectWithCenter(guardPos, true, true);
                zoneB->connectWithCenter(guardPos, true, true);
                const Stack* guard{zoneA->placeZoneGuard(guardPos, connection.guard, zoneB->id)};
                zoneB->updateDistances(guardPos);
                if (!guard) {
                    setOccupied(guardPos, TileType::Free);
                }
                zoneA->addRoadNode(guardPos);
                zoneB->addRoadNode(guardPos);
                zoneA->addMaskedTile(guardPos);
                zoneB->addMaskedTile(guardPos);
                zoneA->addFreePath(guardPos);
                zoneB->addFreePath(guardPos);

                {
                    auto key = std::make_pair(connection.zoneFrom, connection.zoneTo);
                    const int counter = ++connectionLocCounters[key];
                    std::string locUid = "LOC_ZONES_" + std::to_string(connection.zoneFrom) + "_"
                                         + std::to_string(connection.zoneTo) + "_CONN_"
                                         + std::to_string(counter);
                    createLocation(locUid, guardPos, LocationSize::x1);
                }

                connectionMade = true;
                break;
            } else { // size == 1
                if (connection.distance > 0 && forbidden.count(guardPos))
                    continue;

                if (isUsed(guardPos) || isRoad(guardPos) || usedConnectionTiles.count(guardPos))
                    continue;

                Position otherPos{-1, -1};
                const Position dirs[] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
                for (const auto& d : dirs) {
                    Position neighbor = guardPos + d;
                    if (map->isInTheMap(neighbor) && getZoneId(neighbor) == zoneB->id) {
                        otherPos = neighbor;
                        break;
                    }
                }

                if (!otherPos.isValid()) {
                }

                zoneA->connectWithCenter(otherPos, true, true);
                zoneB->connectWithCenter(guardPos, true, true);
                const Stack* guard{zoneA->placeZoneGuard(guardPos, connection.guard, zoneB->id)};
                zoneB->updateDistances(guardPos);
                if (!guard)
                    setOccupied(guardPos, TileType::Free);
                zoneA->addRoadNode(guardPos);
                zoneA->addRoadNode(otherPos);
                zoneB->addRoadNode(guardPos);
                zoneB->addRoadNode(otherPos);
                zoneA->addMaskedTile(guardPos);
                zoneB->addMaskedTile(otherPos);
                zoneA->addFreePath(guardPos);
                zoneB->addFreePath(otherPos);
                usedConnectionTiles.insert(guardPos);
                connectionMade = true;
                {
                    auto key = std::make_pair(connection.zoneFrom, connection.zoneTo);
                    const int counter = ++connectionLocCounters[key];
                    std::string locUid = "LOC_ZONES_" + std::to_string(connection.zoneFrom) + "_"
                                         + std::to_string(connection.zoneTo) + "_CONN_"
                                         + std::to_string(counter);
                    createLocation(locUid, guardPos, LocationSize::x1);
                }
                break;
            }
        }

        if (!connectionMade) {
            if (connection.required) {
                if (isDebugMode()) {
                    std::cout
                        << "Required connection failed: could not place guard/path between zones "
                        << zoneA->id << " & " << zoneB->id << '\n';
                }
                return false;
            } else {
                if (isDebugMode()) {
                    std::cout
                        << "Optional connection skipped: could not place guard/path between zones "
                        << zoneA->id << " & " << zoneB->id << '\n';
                }
                continue;
            }
        }
    }

    return true;
}

void MapGenerator::createObstacles()
{
    // Tighten obstacles to improve visuals
    for (int i = 0; i < 3; ++i) {
        int blockedTiles{};
        int freeTiles{};

        for (int x = 0; x < map->size; ++x) {
            for (int y = 0; y < map->size; ++y) {
                const Position tile{x, y};
                // Only possible tiles can be changed
                if (!isPossible(tile)) {
                    continue;
                }

                int blockedNeighbors{};
                int freeNeighbors{};
                foreachNeighbor(tile,
                                [this, &blockedNeighbors, &freeNeighbors](Position& position) {
                                    if (isBlocked(position)) {
                                        ++blockedNeighbors;
                                    }

                                    if (isFree(position)) {
                                        ++freeNeighbors;
                                    }
                                });

                if (blockedNeighbors > 4) {
                    setOccupied(tile, TileType::Blocked);
                    ++blockedTiles;
                } else if (freeNeighbors > 4) {
                    setOccupied(tile, TileType::Free);
                    ++freeTiles;
                }
            }
        }

        if (isDebugMode()) {
            std::cout << "Set " << blockedTiles << " tiles to BLOCKED and " << freeTiles
                      << " to FREE\n";
        }
    }
}

TemplateZoneId MapGenerator::getZoneId(const Position& position) const
{
    checkIsOnMap(position);

    return zoneColoring[posToIndex(position)];
}

void MapGenerator::setZoneId(const Position& position, TemplateZoneId zoneId)
{
    checkIsOnMap(position);

    zoneColoring[posToIndex(position)] = zoneId;
}

void MapGenerator::checkIsOnMap(const Position& position) const
{
    if (!map->isInTheMap(position)) {
        std::stringstream stream;
        stream << "Tile " << position << " is outside the map";

        throw std::runtime_error(stream.str());
    }
}

bool MapGenerator::isBlocked(const Position& position) const
{
    checkIsOnMap(position);

    return tiles[posToIndex(position)].isBlocked();
}

bool MapGenerator::shouldBeBlocked(const Position& position) const
{
    checkIsOnMap(position);

    return tiles[posToIndex(position)].shouldBeBlocked();
}

bool MapGenerator::isPossible(const Position& position) const
{
    checkIsOnMap(position);

    return tiles[posToIndex(position)].isPossible();
}

bool MapGenerator::isFree(const Position& position) const
{
    checkIsOnMap(position);

    return tiles[posToIndex(position)].isFree();
}

bool MapGenerator::isUsed(const Position& position) const
{
    checkIsOnMap(position);

    return tiles[posToIndex(position)].isUsed();
}

bool MapGenerator::isRoad(const Position& position) const
{
    checkIsOnMap(position);

    return tiles[posToIndex(position)].isRoad();
}

void MapGenerator::setOccupied(const Position& position, TileType value)
{
    checkIsOnMap(position);

    tiles[posToIndex(position)].setOccupied(value);
}

void MapGenerator::setRoad(const Position& position, bool value)
{
    checkIsOnMap(position);

    tiles[posToIndex(position)].setRoad(value);
}

void MapGenerator::foreachNeighbor(const Position& position, std::function<void(Position&)> f)
{
    for (const auto& direction : Position::getDirections()) {
        Position p{position + direction};

        if (map->isInTheMap(p)) {
            f(p);
        }
    }
}

void MapGenerator::foreachDirectNeighbor(const Position& position, std::function<void(Position&)> f)
{
    // Directions are set clockwise, starting from north
    // This is important for road incides!
    // clang-format off
    static const std::array<Position, 4> directions{{
        Position{ 0, -1},
        Position{ 1,  0},
        Position{ 0,  1},
        Position{-1,  0}
    }};
    // clang-format on

    for (const auto& direction : directions) {
        Position p{position + direction};

        if (map->isInTheMap(p)) {
            f(p);
        }
    }
}

void MapGenerator::foreachDiagonalNeighbor(const Position& position,
                                           std::function<void(Position&)> f)
{
    // clang-format off
    static const std::array<Position, 4> directions{{
        Position{-1, -1},
        Position{ 1, -1},
        Position{-1, 1},
        Position{ 1, 1}
    }};
    // clang-format on

    for (const auto& direction : directions) {
        Position p{position + direction};

        if (map->isInTheMap(p)) {
            f(p);
        }
    }
}

float MapGenerator::getNearestObjectDistance(const Position& position) const
{
    checkIsOnMap(position);

    return tiles[posToIndex(position)].getNearestObjectDistance();
}

void MapGenerator::setNearestObjectDistance(const Position& position, float value)
{
    checkIsOnMap(position);

    tiles[posToIndex(position)].setNearestObjectDistance(value);
}

void MapGenerator::createRoads()
{
    std::set<Position> roads;

    for (const auto& it : zones) {
        const auto& zoneRoads{it.second->getRoads()};
        if (zoneRoads.empty())
            continue;

        int roadsPercentage = it.second->getRoadsPercent();
        if (roadsPercentage == 0)
            continue;

        for (const auto& roadInfo : zoneRoads) {
            auto path{roadInfo.path};

            if (roadsPercentage == 100) {
                // All road tiles contains roads
                while (!path.empty()) {
                    auto node{path.top()};
                    path.pop();

                    roads.insert(node.first);
                }
            } else {
                // Create roads with gaps that looks nice.
                // Split road into several parts and place gap tiles between each part.
                // Choose sizes of road parts and gaps randomly.
                const auto roadLength{roadInfo.path.size()};

                const int roadTiles = roadLength * roadsPercentage / 100;
                const int emptyTiles = roadLength - roadTiles;
                // 1 gap in the road for each 10 tiles
                const int gaps{std::max<int>(1, roadLength / 10)};

                const auto gapSizes{constrainedSum(gaps, emptyTiles, randomGenerator)};
                const auto partsSizes{constrainedSum(gaps + 1, roadTiles, randomGenerator)};

                std::size_t index{};

                for (std::size_t i = 0; i < partsSizes.size() && !path.empty(); ++i) {
                    const auto partSize{partsSizes[i]};
                    // Remember road parts
                    for (std::size_t j = 0; j < partSize; ++j) {
                        auto node{path.top()};
                        path.pop();

                        roads.insert(node.first);
                    }

                    // Throw out gap tiles
                    if (i < gapSizes.size()) {
                        const auto gapSize{gapSizes[i]};

                        for (std::size_t j = 0; j < gapSize; ++j) {
                            auto node{path.top()};
                            // Unmark tile, so createRoad() will not treat it
                            // as road when picking road image
                            setRoad(node.first, false);
                            path.pop();
                        }
                    }
                }
            }
        }
    }

    createRoadObjects(roads);
}

void MapGenerator::createRoadObjects(const std::set<Position>& roads)
{
    for (const auto& tile : roads) {
        std::size_t index{};
        int i{};

        // clang-format off
        static const std::array<Position, 4> directions{{
            Position{ 0, -1},
            Position{ 1,  0},
            Position{ 0,  1},
            Position{-1,  0}
        }};
        // clang-format on

        for (const auto& direction : directions) {
            Position p{tile + direction};

            if (map->isInTheMap(p) && !map->getTile(p).isWater() && isRoad(p)) {
                index |= 1 << i;
            }

            ++i;
        }

        // clang-format off
        static const std::array<std::uint8_t, 16> indices{{
            0, // no neigbor roads
            13,
            12,
            8,
            14,
            3,
            9,
            7,
            15,
            11,
            2,
            5,
            10,
            4,
            6,
            1 // all neighbors are roads
        }};
        // clang-format on

        auto roadId{createId(CMidgardID::Type::Road)};
        auto road{std::make_unique<Road>(roadId)};

        assert(index < indices.size());
        road->setIndex(indices[index]);

        // Check position
        if (!map->isInTheMap(tile)) {
            CMidgardID::String roadId{};
            road->getId().toString(roadId);

            std::stringstream stream;
            stream << "Position of road " << roadId.data() << " at " << tile
                   << " is outside of the map\n";
            throw std::runtime_error(stream.str());
        }

        road->setPosition(tile);
        // Mark road tile as used
        setOccupied(tile, TileType::Used);

        map->insertMapElement(*road.get(), road->getId());
        // Store object in scenario map
        insertObject(std::move(road));
    }
}

CMidgardID MapGenerator::getPlayerId(RaceType race) const
{
    const auto it{raceToPlayers.find(race)};
    if (it == raceToPlayers.end()) {
        return emptyId;
    }

    return it->second.first;
}

CMidgardID MapGenerator::getSubraceId(RaceType race) const
{
    const auto it{raceToPlayers.find(race)};
    if (it == raceToPlayers.end()) {
        return emptyId;
    }

    return it->second.second;
}

std::map<SubRaceType, CMidgardID> subraceCache;

CMidgardID MapGenerator::getSubraceId(SubRaceType subraceType)
{
    CMidgardID id = map->getNeutralSubraceId(subraceType);
    if (id != emptyId) {
        return id;
    }

    auto it = subraceCache.find(subraceType);
    if (it != subraceCache.end()) {
        id = it->second;
        map->registerNeutralSubrace(subraceType, id);
        return id;
    }

    id = createId(CMidgardID::Type::SubRace);
    auto subrace = std::make_unique<SubRace>(id);
    subrace->setPlayerId(neutralPlayerId);
    subrace->setType(subraceType);
    subrace->setBanner(map->getSubRaceBanner(subraceType));
    insertObject(std::move(subrace));

    subraceCache[subraceType] = id;
    map->registerNeutralSubrace(subraceType, id);
    return id;
}

void MapGenerator::registerZone(RaceType race)
{
    zonesPerRace[race]++;
    zonesTotal++;
}

std::size_t MapGenerator::getZoneCount(RaceType race)
{
    return zonesPerRace[race];
}

std::size_t MapGenerator::getTotalZoneCount() const
{
    return zonesTotal;
}

const TileInfo& MapGenerator::getTile(const Position& position) const
{
    checkIsOnMap(position);

    return tiles[posToIndex(position)];
}

TileInfo& MapGenerator::getTile(const Position& position)
{
    checkIsOnMap(position);

    return tiles[posToIndex(position)];
}

void MapGenerator::debugTiles(const char* fileName) const
{
    const auto mapSize{mapGenOptions.size};
    std::vector<RgbColor> pixels(mapSize * mapSize);

    for (int i = 0; i < mapSize; ++i) {
        for (int j = 0; j < mapSize; ++j) {
            const std::size_t index = i + mapSize * j;
            const auto& tile{getTile({i, j})};

            if (tile.isRoad()) {
                pixels[index] = RgbColor(175, 175, 175); // grey
            } else if (tile.isUsed()) {
                pixels[index] = RgbColor(237, 177, 100); // yellow
            } else if (tile.isBlocked()) {
                pixels[index] = RgbColor(255, 0, 0); // red
            } else if (tile.isFree()) {
                pixels[index] = RgbColor(255, 255, 255); // white
            } else if (tile.isPossible()) {
                pixels[index] = RgbColor(255, 179, 185); // pink
            } else {
                pixels[index] = RgbColor(0, 0, 0); // black for all other
            }
        }
    }

    Image zonesImage(mapSize, mapSize, pixels);
    zonesImage.write(fileName);
}

void MapGenerator::createCustomSubraces()
{
    const auto& customSubraces = mapGenOptions.mapTemplate->contents.customSubraces.customSubraces;
    for (const auto& info : customSubraces) {
        if (customSubraceIds.find(info.uid) != customSubraceIds.end())
            continue;

        CMidgardID subraceId = createId(CMidgardID::Type::SubRace);
        auto subrace = std::make_unique<SubRace>(subraceId);
        subrace->setPlayerId(neutralPlayerId);
        subrace->setType(SubRaceType::Custom);
        subrace->setBanner(info.banner);
        subrace->setName(info.name);

        insertObject(std::move(subrace));

        customSubraceIds[info.uid] = subraceId;

        if (!info.subraceUnits.empty()) {
            customSubraceUnits[info.uid] = info.subraceUnits;
        }
    }
}

CMidgardID MapGenerator::getSubraceId(const std::string& uid) const
{
    auto it = customSubraceIds.find(uid);
    return (it != customSubraceIds.end()) ? it->second : emptyId;
}

CMidgardID MapGenerator::getSubraceId(const StackInfo& info)
{
    if (!info.customSubraceUid.empty()) {
        return getSubraceId(info.customSubraceUid);
    }
    if (info.owner == RaceType::Neutral && info.subrace != SubRaceType::Neutral) {
        return getSubraceId(info.subrace);
    }
    return getSubraceId(info.owner);
}

CMidgardID MapGenerator::getSubraceId(const CityInfo& info)
{
    if (!info.customSubraceUid.empty()) {
        return getSubraceId(info.customSubraceUid);
    }
    if (info.owner == RaceType::Neutral && info.subrace != SubRaceType::Neutral) {
        return getSubraceId(info.subrace);
    }
    return getSubraceId(info.owner);
}

const std::set<CMidgardID>* MapGenerator::getCustomSubraceUnits(const std::string& uid) const
{
    auto it = customSubraceUnits.find(uid);
    return (it != customSubraceUnits.end()) ? &it->second : nullptr;
}

void MapGenerator::createEvents()
{
    const auto& events = mapGenOptions.mapTemplate->contents.events;

    if (events.empty()) {
        return;
    }

    // Pass 1: create all events and store them, fill uids map
    std::vector<std::unique_ptr<MidEvent>> createdEvents;
    createdEvents.reserve(events.size());

    for (const auto& info : events) {
        auto eventId = createId(CMidgardID::Type::Event);
        auto event = std::make_unique<MidEvent>(eventId);

        event->setName(info.name);
        event->setEnabled(info.enabled);
        event->setOccurOnce(info.occurOnce);
        event->setChance(info.chance);
        event->setRaces(info.races);
        event->setTargetRaces(info.targetRaces);

        if (!info.name.empty()) {
            uids[info.name] = eventId;
        }

        createdEvents.push_back(std::move(event));
    }

    // Pass 2: resolve all condition/effect IDs using the filled uids map
    for (size_t idx = 0; idx < events.size(); ++idx) {
        const auto& info = events[idx];
        auto& event = createdEvents[idx];

        // Helper: resolve uid -> CMidgardID or throw with a clear message
        auto resolveOrThrow = [&](const std::string& uid, const char* what,
                                  bool required = true) -> CMidgardID {
            if (uid.empty()) {
                if (required) {
                    throw std::runtime_error("Event '" + info.name + "': missing '" + what
                                             + "' reference");
                }
                return emptyId;
            }
            auto it = uids.find(uid);
            if (it == uids.end()) {
                throw std::runtime_error("Event '" + info.name + "': " + what + " uid '" + uid
                                         + "' not found (typo? or object not created?)");
            }
            return it->second;
        };

        // ---------- Conditions ----------
        for (auto cond : info.conditions) {
            switch (cond.type) {
            case EventConditionType::EnterLocation:
                cond.locationId = resolveOrThrow(cond.locationUid, "location");
                break;

            case EventConditionType::EnterCity:
            case EventConditionType::OwnCity:
                cond.cityId = resolveOrThrow(cond.cityUid, "city");
                break;

            case EventConditionType::KillStack:
            case EventConditionType::StackExists:
            case EventConditionType::StackOwnItem:
                cond.stackId = resolveOrThrow(cond.stackUid, "stack");
                break;

            case EventConditionType::StackToLocation:
                cond.stackId = resolveOrThrow(cond.stackUid, "stack");
                cond.locationId = resolveOrThrow(cond.locationUid, "location");
                break;

            case EventConditionType::LeaderToCity:
                cond.stackId = resolveOrThrow(cond.stackUid, "stack");
                cond.cityId = resolveOrThrow(cond.cityUid, "city");
                break;

            case EventConditionType::LootRuin:
            case EventConditionType::VisitSite:
                cond.siteId = resolveOrThrow(cond.siteUid, "site");
                break;

            case EventConditionType::ItemToLocation:
                cond.locationId = resolveOrThrow(cond.locationUid, "location");
                // itemId already read directly
                break;

            default:
                break;
            }

            cond.varIndex1 = getVariableId(cond.varName1);
            cond.varIndex2 = getVariableId(cond.varName2);

            if ((cond.type == EventConditionType::VarInRange
                 || cond.type == EventConditionType::VariableCmp)
                && cond.varIndex1 < 0) {
                throw std::runtime_error("Event '" + info.name + "', condition: variable '"
                                         + cond.varName1
                                         + "' not found (declare it in scenarioVariables)");
            }

            if (cond.type == EventConditionType::VarInRange
                && (cond.varMode == VarInRangeMode::And || cond.varMode == VarInRangeMode::Or)
                && cond.varIndex2 < 0) {
                throw std::runtime_error("Event '" + info.name + "', condition: variable '"
                                         + cond.varName2
                                         + "' not found (declare it in scenarioVariables)");
            }

            // Replacement for script
            if (cond.type == EventConditionType::Script && !cond.replacements.empty()) {
                std::string result;
                result.reserve(cond.scriptCode.size());

                std::size_t i = 0;
                while (i < cond.scriptCode.size()) {
                    if (cond.scriptCode[i] == '%') {
                        const std::size_t end = cond.scriptCode.find('%', i + 1);
                        if (end != std::string::npos) {
                            const std::string key = cond.scriptCode.substr(i + 1, end - i - 1);
                            auto it = cond.replacements.find(key);
                            if (it != cond.replacements.end()) {
                                CMidgardID id = resolveOrThrow(
                                    it->second, ("script replacement '" + key + "'").c_str());

                                CMidgardID::String idString{};
                                id.toString(idString);

                                result.append(idString.data());
                                i = end + 1;
                                continue;
                            }
                        }
                    }
                    result.push_back(cond.scriptCode[i]);
                    ++i;
                }

                cond.scriptCode = std::move(result);
            }

            cond.playerId1 = getPlayerId(cond.raceA);
            cond.playerId2 = getPlayerId(cond.raceB);

            event->addCondition(cond);
        }

        // ---------- Effects ----------
        for (auto eff : info.effects) {
            // Location-based effects
            if (eff.type == EventEffectType::CreateStack
                || eff.type == EventEffectType::CastSpellLoc || eff.type == EventEffectType::Fog
                || eff.type == EventEffectType::RemoveMountain
                || eff.type == EventEffectType::ChangeTerrain
                || eff.type == EventEffectType::MoveStack) {
                eff.locationId = resolveOrThrow(eff.locationUid, "location");
            }

            // Stack-based effects
            if (eff.type == EventEffectType::ChangeOwner || eff.type == EventEffectType::ChangeOrder
                || eff.type == EventEffectType::RemoveStack
                || eff.type == EventEffectType::MoveBeside || eff.type == EventEffectType::Battle) {
                eff.stackId = resolveOrThrow(eff.stackUid, "stack");
            }

            // MoveStack — stack optional (empty = activator)
            if (eff.type == EventEffectType::MoveStack) {
                eff.stackId = resolveOrThrow(eff.stackUid, "stack", /*required*/ false);
            }

            // CreateStack — template
            if (eff.type == EventEffectType::CreateStack) {
                eff.stackTemplateId = resolveOrThrow(eff.stackTemplateUid, "stack template");
            }

            // Landmark
            if (eff.type == EventEffectType::RemoveLmark
                || eff.type == EventEffectType::ChangeLandmark) {
                eff.landmarkId = resolveOrThrow(eff.landmarkUid, "landmark");
            }

            // ChangeOrder target (optional)
            if (eff.type == EventEffectType::ChangeOrder) {
                eff.targetId = resolveOrThrow(eff.targetUid, "order target", false);
            }

            // EnableEvent
            if (eff.type == EventEffectType::EnableEvent) {
                eff.eventId = resolveOrThrow(eff.idEvent, "event", false);
            }

            // ChangeOwner - subrace
            if (eff.type == EventEffectType::ChangeOwner) {
                if (!eff.subraceUid.empty()) {
                    eff.subraceId = getSubraceId(eff.subraceUid);
                    if (eff.subraceId == emptyId) {
                        throw std::runtime_error("Event '" + info.name + "': custom subrace uid '"
                                                 + eff.subraceUid
                                                 + "' not found (declare it in customSubraces)");
                    }
                } else if (eff.subrace == SubRaceType::Custom) {
                    eff.subraceId = emptyId;
                } else {
                    eff.subraceId = getSubraceId(eff.subrace);
                }
            }

            // ChangeLandmark - pick new type
            if (eff.type == EventEffectType::ChangeLandmark) {
                auto curIt = placedLandmarkTypes.find(eff.landmarkId);
                if (curIt == placedLandmarkTypes.end()) {
                    throw std::runtime_error("Event '" + info.name + "': landmark uid '"
                                             + eff.landmarkUid
                                             + "' was not placed by this generator");
                }

                const auto& allLandmarks = getGameInfo()->getLandmarksInfo();
                auto curTypeIt = allLandmarks.find(curIt->second);
                if (curTypeIt == allLandmarks.end()) {
                    throw std::runtime_error("Event '" + info.name
                                             + "': current landmark type not found");
                }
                const Position requiredSize = curTypeIt->second->getSize();

                std::vector<const LandmarkInfo*> candidates;
                for (const auto& [typeId, infoPtr] : allLandmarks) {
                    const auto* li = infoPtr.get();
                    const auto& size = li->getSize();
                    if (size.x != requiredSize.x || size.y != requiredSize.y)
                        continue;
                    if (!eff.landmarkTypeIds.empty() && eff.landmarkTypeIds.count(typeId) == 0)
                        continue;
                    if (!eff.landmarkTypes.empty()
                        && eff.landmarkTypes.count(li->getLandmarkType()) == 0)
                        continue;
                    if (contains(eff.landmarkForbiddenIds, typeId))
                        continue;
                    candidates.push_back(li);
                }
                if (candidates.empty()) {
                    throw std::runtime_error("Event '" + info.name + "': no landmark type of size "
                                             + std::to_string(requiredSize.x) + "x"
                                             + std::to_string(requiredSize.y) + " matches filter");
                }
                const auto* picked = *getRandomElement(candidates, randomGenerator);
                eff.landmarkTypeId = picked->getLandmarkId();
            }

            // Win
            if (eff.type == EventEffectType::Win) {
                resolveWinEffect(eff);
            }

            // ModifyVariable
            if (eff.type == EventEffectType::ModifyVariable) {
                eff.varIndex = getVariableId(eff.varName);
                if (eff.varIndex < 0) {
                    throw std::runtime_error("Event '" + info.name + "': variable '" + eff.varName
                                             + "' not found (declare it in scenarioVariables)");
                }
            }

            eff.playerId1 = getPlayerId(eff.raceA);
            eff.playerId2 = getPlayerId(eff.raceB);

            if (eff.type == EventEffectType::CastSpell
                || eff.type == EventEffectType::CastSpellLoc) {
                resolveCastSpellEffect(eff);
            }

            if (eff.type == EventEffectType::Win) {
                resolveWinEffect(eff);
            }

            // Races -> playerIds (for Fog)
            if (eff.type == EventEffectType::Fog) {
                for (auto race : eff.races) {
                    CMidgardID id = getPlayerId(race);
                    if (id != emptyId) {
                        eff.playerIds.push_back(id);
                    }
                }
                if (eff.playerIds.empty()) {
                    throw std::runtime_error("Event '" + info.name
                                             + "': Fog effect has no matching players "
                                               "(check 'races')");
                }
            }

            event->addEffect(eff);
        }

        insertObject(std::move(event));
    }
}

int MapGenerator::getVariableId(const std::string& name) const
{
    const auto* vars = map->getScenarioVariables();
    if (!vars)
        return -1;
    return vars->getVariableIndex(name);
}

void MapGenerator::resolveWinEffect(EventEffectInfo& eff) const
{
    if (eff.race == RaceType::Neutral) {
        eff.playerId1 = emptyId;
        eff.winScenario = false;
    } else {
        CMidgardID playerId = getPlayerId(eff.race);
        if (playerId != emptyId) {
            eff.playerId1 = playerId;
            eff.winScenario = true;
        } else {
            eff.playerId1 = emptyId;
            eff.winScenario = false;
        }
    }
}

void MapGenerator::resolveCastSpellEffect(EventEffectInfo& eff) const
{
    if (eff.race == RaceType::Neutral) {
        eff.playerId1 = emptyId;
    } else {
        eff.playerId1 = getPlayerId(eff.race);
        if (eff.playerId1 == emptyId) {
            eff.playerId1 = neutralPlayerId;
        }
    }
}

const UnitInfo* MapGenerator::pickStackLeader(std::size_t& unusedValue,
                                              std::size_t& valuesConsumed,
                                              const std::vector<std::size_t>& unitValues,
                                              std::set<CMidgardID> leaderIds)
{
    auto& rand{randomGenerator};

    std::vector<const UnitInfo*> candidates;
    for (const auto* info : getGameInfo()->getLeaders()) {
        if (leaderIds.count(info->getUnitId())) {
            candidates.push_back(info);
        }
    }
    for (const auto* info : getGameInfo()->getNobles()) {
        if (leaderIds.count(info->getUnitId())) {
            candidates.push_back(info);
        }
    }

    if (candidates.empty()) {
        return nullptr;
    }

    const UnitInfo* leaderInfo = *getRandomElement(candidates, rand);

    std::size_t unused = unusedValue;
    for (std::size_t i = 0; i < unitValues.size(); ++i) {
        unused += unitValues[i];
        valuesConsumed = i + 1;
        if (i == 0 && leaderInfo->isBig()) {
            continue;
        }
        if (unused > leaderInfo->getValue()) {
            break;
        }
    }
    if (unused < leaderInfo->getValue()) {
        unusedValue = 0;
    } else {
        unusedValue = unused - leaderInfo->getValue();
    }
    return leaderInfo;
}

const UnitInfo* MapGenerator::createStackLeader(std::size_t& unusedValue,
                                                std::size_t& valuesConsumed,
                                                const std::vector<std::size_t>& unitValues,
                                                const std::set<SubRaceType>& allowedSubraces,
                                                const std::set<CMidgardID>& allowedUnitIds,
                                                const std::set<CMidgardID>& forbiddenIds)
{
    auto& rand{randomGenerator};

    // How many failed attempts considered as a stop condition
    constexpr std::size_t totalFails{20};
    // How fast minValue coefficient decreases after each unsuccessfull attempt
    constexpr float minValueCoeffDecrease{0.05f};
    // Coefficient that determines minimum leader value for pick.
    // Gradually decreased if we struggle to pick leader
    float minValueCoeff{0.5f};
    // How many times we failed to pick a leader
    std::size_t failedAttempts{0};

    while (failedAttempts < totalFails) {
        std::size_t unused = unusedValue;

        for (std::size_t i = 0; i < unitValues.size(); ++i) {
            const std::size_t value = unitValues[i] + unused;

            const float minValue = value * minValueCoeff;
            // We can't choose a large squad if the experience is divided into 6 parts
            const bool canPlaceBig = unitValues.size() < 6;

            auto filter = [allowedSubraces, &allowedUnitIds, canPlaceBig, minValue,
                           value](const UnitInfo* info) {
                bool allowed;
                if (allowedSubraces.empty() && allowedUnitIds.empty()) {
                    allowed = true;
                } else {
                    allowed = allowedSubraces.count(info->getSubrace())
                              || allowedUnitIds.count(info->getUnitId());
                }
                if (!allowed)
                    // Remove units of subraces that are not allowed
                    return true;

                if (!canPlaceBig && info->isBig())
                    // Remove big units if we can not place them
                    return true;
                return static_cast<float>(info->getValue()) < minValue || info->getValue() > value;
            };

            auto noForbiddenOnTemplate = [this](const UnitInfo* info) {
                return contains(mapGenOptions.mapTemplate->settings.forbiddenUnits,
                                info->getUnitId());
            };

            auto noForbiddenOnGroup = [this, &forbiddenIds](const UnitInfo* info) {
                return contains(forbiddenIds, info->getUnitId());
            };

            const UnitInfo* leaderInfo{pickLeader(rand, {filter, noForbiddenOnTemplate,
                                                         noForbiddenOnGroup, noForbiddenUnit})};
            if (leaderInfo) {
                // Accumulate unused value after picking a leader
                unusedValue = value - leaderInfo->getValue();
                valuesConsumed = i + 1;

                return leaderInfo;
            }

            // Could not pick leader.
            // Consume next unit value for leader pick and remember all unused
            unused = value;
        }

        // Consumed all unit values and still could not pick leader.
        // Decrease minValue range, count how many times we failed
        minValueCoeff = std::max(0.f, minValueCoeff - minValueCoeffDecrease);
        ++failedAttempts;
    }

    // Could not pick any leader.
    // Either constraints are too tight, or something wrong with value (or unit values)
    // Pick weakest one just to create the stack and do not lose its value
    const auto& leaders{getGameInfo()->getLeaders()};
    auto it = std::find_if(leaders.begin(), leaders.end(), [](const UnitInfo* info) {
        return info->getValue() == getGameInfo()->getMinLeaderValue();
    });
    if (it != leaders.end()) {
        std::cerr << "Could not pick leader, place weakest\n";
        unusedValue = 0;
        valuesConsumed = 0;
        return *it;
    }

    return nullptr;
}

void MapGenerator::createGroup(std::size_t& unusedValue,
                               std::set<int>& positions,
                               GroupUnits& groupUnits,
                               const std::vector<std::size_t>& unitValues,
                               const std::set<SubRaceType>& allowedSubraces,
                               const std::set<CMidgardID>& allowedUnitIds,
                               const std::set<CMidgardID>& forbiddenIds,
                               int& remainingSlots)
{
    auto& rand{randomGenerator};

    std::size_t valueIndex = 0;

    while (valueIndex < unitValues.size() && remainingSlots > 0 && !positions.empty()) {
        const std::size_t value = unitValues[valueIndex] + unusedValue;

        // Random-order snapshot of currently free slots.
        // Taking a snapshot lets us iterate over ALL slots at each minValue level
        // without mutating the source set while we search.
        std::vector<int> slotPool(positions.begin(), positions.end());
        randomShuffle(slotPool, rand);

        const UnitInfo* picked = nullptr;
        int pickedPosition = -1;
        bool pickedCanPlaceBig = false;
        bool pickedFrontline = false;

        // Outer loop: relax the min-value threshold.
        // Inner loop: try EVERY free slot at the current threshold.
        // Only after all slots failed do we lower the threshold.
        for (float minValueCoeff = 0.95f; minValueCoeff >= 0.f && !picked; minValueCoeff -= 0.05f) {

            const auto minValue = static_cast<std::size_t>(value * minValueCoeff);

            for (int candidate : slotPool) {
                const bool frontline = candidate % 2 == 0;
                const int secondPosition = frontline ? candidate + 1 : candidate - 1;
                const bool canPlaceBig = (remainingSlots >= 2) && positions.count(candidate)
                                         && positions.count(secondPosition)
                                         && positions.size() > unitValues.size();

                auto filter = [allowedSubraces, &allowedUnitIds, canPlaceBig,
                               frontline](const UnitInfo* info) {
                    bool allowed;
                    if (allowedSubraces.empty() && allowedUnitIds.empty()) {
                        allowed = true;
                    } else {
                        allowed = allowedSubraces.count(info->getSubrace())
                                  || allowedUnitIds.count(info->getUnitId());
                    }
                    if (!allowed)
                        return true;
                    if (!canPlaceBig && info->isBig())
                        return true;
                    if (canPlaceBig)
                        return false;
                    if (frontline && info->getAttackReach() != ReachType::Adjacent)
                        return true;
                    if (!frontline && info->getAttackReach() == ReachType::Adjacent)
                        return true;
                    return false;
                };

                auto noWrongValue = [minValue, value](const UnitInfo* info) {
                    return info->getValue() < minValue || info->getValue() > value;
                };
                auto noForbiddenOnTemplate = [this](const UnitInfo* info) {
                    return contains(mapGenOptions.mapTemplate->settings.forbiddenUnits,
                                    info->getUnitId());
                };
                auto noForbiddenOnGroup = [this, &forbiddenIds](const UnitInfo* info) {
                    return contains(forbiddenIds, info->getUnitId());
                };

                const UnitInfo* info = pickUnit(rand, {filter, noWrongValue, noForbiddenOnTemplate,
                                                       noForbiddenOnGroup, noForbiddenUnit});
                if (info) {
                    picked = info;
                    pickedPosition = candidate;
                    pickedCanPlaceBig = canPlaceBig;
                    pickedFrontline = frontline;
                    break;
                }
            }

            if (minValueCoeff <= 0.f)
                break;
        }

        if (picked) {
            unusedValue = value - picked->getValue();
            ++valueIndex;

            if (picked->isBig()) {
                const int secondPosition = (pickedPosition % 2 == 0) ? pickedPosition + 1
                                                                     : pickedPosition - 1;
                remainingSlots -= 2;
                positions.erase(pickedPosition);
                groupUnits[pickedPosition] = picked;
                positions.erase(secondPosition);
                groupUnits[secondPosition] = picked;
            } else {
                // If we were allowed to place a big unit (pair of slots free) but
                // picked a small one, relocate it into the half of the pair that
                // matches its reach type.
                int placePosition = pickedPosition;
                if (pickedCanPlaceBig && pickedFrontline
                    && picked->getAttackReach() != ReachType::Adjacent) {
                    placePosition = pickedPosition + 1;
                } else if (pickedCanPlaceBig && !pickedFrontline
                           && picked->getAttackReach() == ReachType::Adjacent) {
                    placePosition = pickedPosition - 1;
                }

                remainingSlots -= 1;
                positions.erase(placePosition);
                groupUnits[placePosition] = picked;
            }
        } else {
            // Nothing fits anywhere at any threshold — pile the value up
            // so the next value slot gets a larger budget.
            unusedValue += unitValues[valueIndex];
            ++valueIndex;
        }
    }

    // Any leftover value slots (because we ran out of slots or positions)
    for (; valueIndex < unitValues.size(); ++valueIndex) {
        unusedValue += unitValues[valueIndex];
    }
}

void MapGenerator::tightenGroup(std::size_t& unusedValue,
                                std::set<int>& positions,
                                GroupUnits& groupUnits,
                                const std::set<SubRaceType>& allowedSubraces,
                                const std::set<CMidgardID>& allowedUnitIds,
                                const std::set<CMidgardID>& forbiddenIds,
                                int maxAdditionalUnits)
{
    if (maxAdditionalUnits <= 0 || positions.empty()
        || unusedValue < getGameInfo()->getMinSoldierValue())
        return;

    auto& rand{randomGenerator};

    // First pass: standard filters, coefficient from 0.9 down to 0.0
    while (maxAdditionalUnits > 0 && !positions.empty()
           && unusedValue >= getGameInfo()->getMinSoldierValue()) {
        int position = *positions.begin();
        const auto frontline = position % 2 == 0;
        const auto secondPosition = frontline ? position + 1 : position - 1;
        const auto canPlaceBig = (maxAdditionalUnits >= 2) && positions.count(position)
                                 && positions.count(secondPosition);

        bool found = false;

        for (float coeff = 0.9f; coeff >= 0.0f && !found; coeff -= 0.05f) {
            auto value = unusedValue;
            auto minValue = static_cast<std::size_t>(value * coeff);

            auto noWrongValue = [minValue, value](const UnitInfo* info) {
                return info->getValue() < minValue || info->getValue() > value;
            };

            auto filter = [allowedSubraces, &allowedUnitIds, canPlaceBig,
                           frontline](const UnitInfo* info) {
                bool allowed;
                if (allowedSubraces.empty() && allowedUnitIds.empty()) {
                    allowed = true;
                } else {
                    allowed = allowedSubraces.count(info->getSubrace())
                              || allowedUnitIds.count(info->getUnitId());
                }
                if (!allowed)
                    return true;
                if (!canPlaceBig && info->isBig())
                    return true;
                if (canPlaceBig)
                    return false;
                if (frontline && info->getAttackReach() != ReachType::Adjacent)
                    return true;
                if (!frontline && info->getAttackReach() == ReachType::Adjacent)
                    return true;
                return false;
            };

            auto noForbiddenOnTemplate = [this](const UnitInfo* info) {
                return contains(mapGenOptions.mapTemplate->settings.forbiddenUnits,
                                info->getUnitId());
            };
            auto noForbiddenOnGroup = [this, &forbiddenIds](const UnitInfo* info) {
                return contains(forbiddenIds, info->getUnitId());
            };

            const UnitInfo* info = pickUnit(rand, {filter, noWrongValue, noForbiddenOnTemplate,
                                                   noForbiddenOnGroup, noForbiddenUnit});
            if (info) {
                unusedValue = value - info->getValue();
                if (info->isBig()) {
                    positions.erase(position);
                    groupUnits[position] = info;
                    positions.erase(secondPosition);
                    groupUnits[secondPosition] = info;
                    maxAdditionalUnits -= 2;
                } else {
                    if (canPlaceBig && frontline && info->getAttackReach() != ReachType::Adjacent) {
                        position = secondPosition;
                    } else if (canPlaceBig && !frontline
                               && info->getAttackReach() == ReachType::Adjacent) {
                        position = secondPosition;
                    }
                    positions.erase(position);
                    groupUnits[position] = info;
                    maxAdditionalUnits -= 1;
                }
                found = true;
                break;
            }
        }

        if (!found) {
            // Could not find a unit for this slot — skip it, keep value for next slots
            positions.erase(position);
            if (canPlaceBig && positions.count(secondPosition)) {
                positions.erase(secondPosition);
            }
        }
    }

    // Second pass: if slots and value remain, try with relaxed filters
    // (ignore frontline and reach, keep subrace and forbidden restrictions)
    while (maxAdditionalUnits > 0 && !positions.empty()
           && unusedValue >= getGameInfo()->getMinSoldierValue()) {
        int position = *positions.begin();
        const auto secondPosition = position % 2 == 0 ? position + 1 : position - 1;
        const auto canPlaceBig = (maxAdditionalUnits >= 2) && positions.count(position)
                                 && positions.count(secondPosition);

        bool found = false;

        for (float coeff = 0.9f; coeff >= 0.0f && !found; coeff -= 0.05f) {
            auto value = unusedValue;
            auto minValue = static_cast<std::size_t>(value * coeff);

            auto noWrongValue = [minValue, value](const UnitInfo* info) {
                return info->getValue() < minValue || info->getValue() > value;
            };

            // Relaxed filter: only subrace and big/small, ignore position type
            auto looseFilter = [allowedSubraces, &allowedUnitIds,
                                canPlaceBig](const UnitInfo* info) {
                bool allowed;
                if (allowedSubraces.empty() && allowedUnitIds.empty()) {
                    allowed = true;
                } else {
                    allowed = allowedSubraces.count(info->getSubrace())
                              || allowedUnitIds.count(info->getUnitId());
                }
                if (!allowed)
                    return true;
                if (!canPlaceBig && info->isBig())
                    return true;
                return false;
            };

            auto noForbiddenOnTemplate = [this](const UnitInfo* info) {
                return contains(mapGenOptions.mapTemplate->settings.forbiddenUnits,
                                info->getUnitId());
            };
            auto noForbiddenOnGroup = [this, &forbiddenIds](const UnitInfo* info) {
                return contains(forbiddenIds, info->getUnitId());
            };

            const UnitInfo* info = pickUnit(rand, {looseFilter, noWrongValue, noForbiddenOnTemplate,
                                                   noForbiddenOnGroup, noForbiddenUnit});
            if (info) {
                unusedValue = value - info->getValue();
                if (info->isBig()) {
                    positions.erase(position);
                    groupUnits[position] = info;
                    positions.erase(secondPosition);
                    groupUnits[secondPosition] = info;
                    maxAdditionalUnits -= 2;
                } else {
                    positions.erase(position);
                    groupUnits[position] = info;
                    maxAdditionalUnits -= 1;
                }
                found = true;
                break;
            }
        }

        if (!found) {
            positions.erase(position);
            if (canPlaceBig && positions.count(secondPosition)) {
                positions.erase(secondPosition);
            }
        }
    }
}

MapGenerator::StackComposition MapGenerator::generateStackComposition(const StackInfo& stackInfo,
                                                                      bool neutralOwner)
{
    StackComposition comp;

    const auto& stackValue{stackInfo.groupInfo.value};
    if (!stackValue) {
        return comp; // leader == nullptr
    }
    int strength = static_cast<int>(randomGenerator.pickValue(stackValue));

    // Slot limits. If maxSlots < minSlots, max takes priority.
    int maxSlots = std::clamp<int>(static_cast<int>(stackInfo.groupInfo.maxSlots), 1, 6);

    // Maximum soldiers count limited by value.
    // Guard against negative value (strength below min leader value) to avoid
    // calling nextInteger with negative upper bound.
    int soldiersStrength{strength - getGameInfo()->getMinLeaderValue()};
    const int maxUnitsFromValue = std::min(5,
                                           std::max(0, soldiersStrength
                                                           / getGameInfo()->getMinSoldierValue()));

    // Slot-derived bounds on soldiers count (leader is always present):
    //  - At most (maxSlots - 1) soldiers, each occupying at least 1 slot.
    //  - At least ceil(minSlots / 2) - 1 soldiers, each occupying at most 2 slots.
    const int maxSoldiersFromSlots = std::max(0, maxSlots - 1);

    const int maxSoldiersPossible = std::min(maxUnitsFromValue, maxSoldiersFromSlots);

    int soldiersTotal{randomGenerator.nextInteger(0, maxSoldiersPossible)};
    int unitsTotal = soldiersTotal + 1;

    // Generate costs for all units (leader + soldiers) at once
    auto unitValues = constrainedSum(unitsTotal, strength, randomGenerator);

    std::size_t unusedValue{0};
    std::size_t valuesConsumed{0};

    // Allowed unit IDs from custom subraces
    std::set<CMidgardID> allowedUnitIds;
    for (const auto& uid : stackInfo.groupInfo.customSubraceUids) {
        auto units = getCustomSubraceUnits(uid);
        if (units) {
            allowedUnitIds.insert(units->begin(), units->end());
        }
    }

    // Pick leader
    const UnitInfo* leaderInfo{};

    if (!stackInfo.leaderIds.empty()) {
        leaderInfo = pickStackLeader(unusedValue, valuesConsumed, unitValues, stackInfo.leaderIds);
    }

    if (!leaderInfo) {
        leaderInfo = createStackLeader(unusedValue, valuesConsumed, unitValues,
                                       stackInfo.groupInfo.subraceTypes, allowedUnitIds,
                                       stackInfo.groupInfo.forbiddenIds);
    }

    if (!leaderInfo) {
        std::string msg{"Could not pick stack leader. Stack value: "};
        msg += std::to_string(strength);
        msg += ". Units total: ";
        msg += std::to_string(unitsTotal);
        throw std::runtime_error(msg);
    }

    // Positions in group
    std::set<int> positions{0, 1, 2, 3, 4, 5};
    std::size_t leaderPosition{2};

    // Place leader
    if (leaderInfo->isBig()) {
        positions.erase(leaderPosition);
        positions.erase(leaderPosition + 1);
    } else if (isSupport(*leaderInfo)) {
        leaderPosition = 3;
        positions.erase(leaderPosition);
    } else if (leaderInfo->getAttackReach() != ReachType::Adjacent) {
        leaderPosition = 3;
        positions.erase(leaderPosition);
    } else {
        positions.erase(leaderPosition);
    }

    GroupUnits soldiers = {{nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}};

    // Maximum number of soldiers (considering leadership)
    int maxSoldiers = 0;

    if (neutralOwner) {
        maxSoldiers = 5;
    } else {
        int baseLeadership = leaderInfo->isBig() ? 2 : 1;
        int modifiersLeadership = 0;
        if (!stackInfo.leaderModifiers.empty()) {
            for (auto modifierId : stackInfo.leaderModifiers) {
                if (modifierId == CMidgardID("G000UM9031")) {
                    modifiersLeadership += 1;
                }
            }
        }
        maxSoldiers = std::min(6, std::max(0, leaderInfo->getLeadership() - baseLeadership
                                                  + modifiersLeadership));
    }

    // Remaining values after leader
    std::vector<std::size_t> remainingValues;
    if (valuesConsumed < unitValues.size()) {
        remainingValues.assign(unitValues.begin() + valuesConsumed, unitValues.end());
    }

    std::sort(remainingValues.begin(), remainingValues.end(), std::greater<std::size_t>());

    // Leader occupies 1 (small) or 2 (big) slots; compute remaining slot budget.
    const int leaderSlots = leaderInfo->isBig() ? 2 : 1;

    int availableSlots = static_cast<int>(positions.size());
    const int maxSoldiersSlots = std::max(0, maxSlots - leaderSlots);
    int soldiersToCreate = std::min(
        {static_cast<int>(remainingValues.size()), maxSoldiers, availableSlots, maxSoldiersSlots});

    if (soldiersToCreate > 0 && remainingValues.size() > static_cast<size_t>(soldiersToCreate)) {
        for (size_t i = soldiersToCreate; i < remainingValues.size(); ++i) {
            remainingValues[soldiersToCreate - 1] += remainingValues[i];
        }
        remainingValues.resize(soldiersToCreate);
    } else if (soldiersToCreate == 0 && !remainingValues.empty()) {
        for (auto v : remainingValues) {
            unusedValue += v;
        }
        remainingValues.clear();
    }

    if (soldiersToCreate > 0) {
        createGroup(unusedValue, positions, soldiers, remainingValues,
                    stackInfo.groupInfo.subraceTypes, allowedUnitIds,
                    stackInfo.groupInfo.forbiddenIds, soldiersToCreate);
    }

    // Count how many soldiers are actually placed
    std::set<const UnitInfo*> uniqueSoldiers;
    for (int i = 0; i < 6; ++i) {
        if (soldiers[i]) {
            uniqueSoldiers.insert(soldiers[i]);
        }
    }
    int soldiersCount = static_cast<int>(uniqueSoldiers.size());

    // Count actually used slots: leader + every occupied position.
    // A big unit appears in two positions with the same pointer, so it is counted twice,
    // which is exactly what we want (2 slots).
    int usedSlots = leaderSlots;
    for (int i = 0; i < 6; ++i) {
        if (soldiers[i]) {
            ++usedSlots;
        }
    }
    const int maxAdditionalSlots = std::max(0, maxSlots - usedSlots);

    int maxAdditionalUnits = std::max(0, maxSoldiers - soldiersCount);
    maxAdditionalUnits = std::min(maxAdditionalUnits, maxAdditionalSlots);

    if (maxAdditionalUnits > 0) {
        tightenGroup(unusedValue, positions, soldiers, stackInfo.groupInfo.subraceTypes,
                     allowedUnitIds, stackInfo.groupInfo.forbiddenIds, maxAdditionalUnits);
    }

    comp.leader = leaderInfo;
    comp.leaderPosition = leaderPosition;
    comp.units = soldiers;
    return comp;
}

void MapGenerator::createStackTemplates()
{
    const auto& templates = mapGenOptions.mapTemplate->contents.stackTemplates.stackTemplates;

    std::size_t index = 0;

    for (const auto& info : templates) {
        ++index;

        const std::string autoUid = "STACK_TEMPLATE_" + std::to_string(index);

        const bool neutralOwner = (info.stack.owner == RaceType::Neutral);
        StackComposition comp = generateStackComposition(info.stack, neutralOwner);
        if (!comp.leader)
            continue;

        auto templateId = createId(CMidgardID::Type::StackTemplate);
        auto tmpl = std::make_unique<MidStackTemplate>(templateId);

        CMidgardID ownerId = getPlayerId(info.stack.owner);
        if (ownerId == emptyId)
            ownerId = neutralPlayerId;
        tmpl->setOwnerId(ownerId);

        CMidgardID subraceId = getSubraceId(info.stack);
        if (subraceId == emptyId)
            subraceId = neutralSubraceId;
        tmpl->setSubraceId(subraceId);

        tmpl->setLeaderId(comp.leader->getUnitId());
        tmpl->setLeaderLevel(static_cast<std::uint8_t>(comp.leader->getLevel()));

        std::string leaderName = info.stack.name;
        if (leaderName.empty()) {
            leaderName = getUnitName(*comp.leader, randomGenerator, neutralOwner);
        }
        tmpl->setName(leaderName);

        CMidgardID orderTargetId = emptyId;
        if (!info.stack.order.targetUid.empty()) {
            auto it = uids.find(info.stack.order.targetUid);
            if (it != uids.end())
                orderTargetId = it->second;
        }
        tmpl->setOrderTargetId(orderTargetId);
        tmpl->setOrder(info.stack.order.type);
        tmpl->setAiPriority(info.stack.aiPriority);

        // ---- UNIT_N / POS_N ----
        std::vector<std::pair<CMidgardID, std::uint8_t>> uniqueUnits;
        std::array<std::int32_t, 6> slotToUnitIndex;
        slotToUnitIndex.fill(-1);

        uniqueUnits.push_back(
            {comp.leader->getUnitId(), static_cast<std::uint8_t>(comp.leader->getLevel())});
        slotToUnitIndex[comp.leaderPosition] = 0;
        if (comp.leader->isBig() && comp.leaderPosition + 1 < 6) {
            slotToUnitIndex[comp.leaderPosition + 1] = 0;
        }

        for (int slot = 0; slot < 6; ++slot) {
            if (slotToUnitIndex[slot] >= 0)
                continue;

            const UnitInfo* ui = comp.units[slot];
            if (!ui)
                continue;

            if (slot > 0 && comp.units[slot - 1] == ui && slotToUnitIndex[slot - 1] >= 0) {
                slotToUnitIndex[slot] = slotToUnitIndex[slot - 1];
                continue;
            }

            std::int32_t unitIdx = static_cast<std::int32_t>(uniqueUnits.size());
            uniqueUnits.push_back({ui->getUnitId(), static_cast<std::uint8_t>(ui->getLevel())});
            slotToUnitIndex[slot] = unitIdx;
        }

        for (const auto& [unitId, level] : uniqueUnits) {
            tmpl->addUnit({unitId, level});
        }
        for (int slot = 0; slot < 6; ++slot) {
            tmpl->setSlot(static_cast<std::size_t>(slot), slotToUnitIndex[slot]);
        }

        for (const auto& modifierId : info.stack.leaderModifiers) {
            tmpl->addModifier({static_cast<std::uint32_t>(comp.leaderPosition), modifierId});
        }

        uids[autoUid] = templateId;
        if (!info.uid.empty() && info.uid != autoUid) {
            uids[info.uid] = templateId;
        }

        insertObject(std::move(tmpl));
    }
}

void MapGenerator::createLocation(const std::string& uid,
                                  const Position& position,
                                  LocationSize size)
{
    if (uid.empty()) {
        return;
    }
    if (isLocationNameUsed(uid)) {
        return;
    }
    if (!position.isValid() || !map->isInTheMap(position)) {
        return;
    }

    auto locId = createId(CMidgardID::Type::Location);
    auto loc = std::make_unique<Location>(locId);
    loc->setUid(uid);
    loc->setPosition(position);
    loc->setSize(size);

    auto savedId = loc->getId();
    insertObject(std::move(loc));
    registerLocationName(uid);
    uids[uid] = savedId;
}

} // namespace rsg
