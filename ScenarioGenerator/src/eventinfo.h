/*
 * This file is part of the random scenario generator for Disciples 2.
 * (https://github.com/VladimirMakeev/D2RSG)
 * Copyright (C) 2026 Alexey Voskresensky.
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
#pragma once

#include "currency.h"
#include "enums.h"
#include "position.h"
#include "rsgid.h"
#include <map>
#include <set>
#include <string>
#include <vector>

namespace rsg {

struct EventConditionInfo
{
    EventConditionType type{EventConditionType::None};

    // Common fields
    std::string uid;
    std::string targetUid;

    int frequency{0};
    std::string locationUid;
    std::string cityUid;
    std::string stackUid;
    CMidgardID locationId;
    CMidgardID cityId;
    CMidgardID stackId;
    CMidgardID itemId;
    CMidgardID spellId;
    CMidgardID siteId;
    bool exist{true};

    // Scenario variables
    std::string varName1;
    std::string varName2;
    uint32_t varIndex1{0};
    uint32_t varIndex2{0};
    uint32_t varMin1{0};
    uint32_t varMin2{0};
    uint32_t varMax1{0};
    uint32_t varMax2{0};
    VarInRangeMode varMode{VarInRangeMode::Single};
    CompareMode cmpMode{CompareMode::Equal};

    // Diplomacy / alliance
    CMidgardID playerId1;
    CMidgardID playerId2;
    RaceType raceA{RaceType::Neutral};
    RaceType raceB{RaceType::Neutral};
    uint32_t relation{0};

    // Owner
    RaceType ownerRace{RaceType::Neutral};

    // Game mode
    GameMode gameMode{GameMode::Single};

    // Player type
    bool playerTypeAI{false};

    // Land transformation
    uint32_t landPercent{0};

    // Site (merchant, mage, etc.)
    std::string siteUid;

    // Resources
    bool greater{false};
    Currency bank;

    // Script
    std::string scriptCode;
    std::string scriptDesc;
    std::map<std::string, std::string> replacements;
};

struct EventEffectInfo
{
    EventEffectType type{EventEffectType::None};

    // Common fields
    std::string uid;
    std::string targetUid;

    std::string locationUid;
    std::string stackUid;
    std::string stackTemplateUid;
    std::string subraceUid;
    std::string landmarkUid;
    CMidgardID locationId;
    CMidgardID stackId;
    CMidgardID stackTemplateId;
    CMidgardID targetId;
    CMidgardID subraceId;
    CMidgardID landmarkId;
    CMidgardID itemId;
    CMidgardID spellId;

    // Win / lose
    bool winScenario{false};
    std::string objective;

    // Give to capital
    bool toCapital{false};

    // Diplomacy / alliance
    CMidgardID playerId1;
    CMidgardID playerId2;
    RaceType race{RaceType::Neutral};
    RaceType raceA{RaceType::Neutral};
    RaceType raceB{RaceType::Neutral};
    uint32_t relation{0};
    bool alwaysAtWar{false};
    bool permanentAlliance{false};

    // Popup
    std::string popupText;
    std::string music;
    std::string sound;
    std::string image;
    std::string image2;
    PopupTarget popupTarget{PopupTarget::Trigger};
    bool leftSide{false};
    bool portrait{false};

    // Change order
    OrderType order{OrderType::Stand};

    // Change terrain
    TerrainType terrain{TerrainType::Neutral};
    uint32_t radius{1};

    // Event
    std::string idEvent;
    CMidgardID eventId;
    bool enable{true};

    // Modify variable
    std::string varName;
    int varIndex{-1};
    ModifyVariable operation{ModifyVariable::Set};
    int value{0};

    // Move the stack that triggered the event
    bool moveTrigger{true};

    // Destroy item
    bool triggerOnly{false};

    // Remove stack
    bool firstOnly{false};

    // Change landmark
    CMidgardID landmarkTypeId;
    std::set<CMidgardID> landmarkTypeIds;
    std::set<LandmarkType> landmarkTypes;
    std::set<CMidgardID> landmarkForbiddenIds;

    // Change owner
    SubRaceType subrace{SubRaceType::Custom};
    bool animation{true};

    // Fog / Unfog
    FogSize fogSize{FogSize::x1};
    std::set<RaceType> races;
    std::vector<CMidgardID> playerIds;
};

struct EventInfo
{
    std::string name;
    bool enabled{true};
    bool occurOnce{true};
    int chance{100};

    std::set<RaceType> races;
    std::set<RaceType> targetRaces;
    std::vector<EventConditionInfo> conditions;
    std::vector<EventEffectInfo> effects;
};

} // namespace rsg