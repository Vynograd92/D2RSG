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

#include "maptemplatereader.h"
#include "containers.h"
#include "exceptions.h"
#include "maptemplate.h"
#include <fstream>
#include <iostream>
#include <lua.hpp>
#include <sol/sol.hpp>

namespace rsg {

using OptionalTable = sol::optional<sol::table>;
using OptionalTableArray = sol::optional<std::vector<sol::table>>;
using StringSet = std::set<std::string>;

static std::string readFile(const std::filesystem::path& file)
{
    std::ifstream stream(file);
    return std::string(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
}

void bindLuaApi(sol::state& lua)
{
    lua.open_libraries(sol::lib::base, sol::lib::package, sol::lib::math, sol::lib::table,
                       sol::lib::os, sol::lib::io);

    // clang-format off
    lua.new_enum("Race",
        "Human", RaceType::Human,
        "Undead", RaceType::Undead,
        "Heretic", RaceType::Heretic,
        "Dwarf", RaceType::Dwarf,
        "Neutral", RaceType::Neutral,
        "Elf", RaceType::Elf,
        "Random", RaceType::Random
    );

    lua.new_enum("Subrace",
        "Custom", SubRaceType::Custom,
        "Human", SubRaceType::Human,
        "Undead", SubRaceType::Undead,
        "Heretic", SubRaceType::Heretic,
        "Dwarf", SubRaceType::Dwarf,
        "Neutral", SubRaceType::Neutral,
        "NeutralHuman", SubRaceType::NeutralHuman,
        "NeutralElf", SubRaceType::NeutralElf,
        "NeutralGreenSkin", SubRaceType::NeutralGreenSkin,
        "NeutralDragon", SubRaceType::NeutralDragon,
        "NeutralMarsh", SubRaceType::NeutralMarsh,
        "NeutralWater", SubRaceType::NeutralWater,
        "NeutralBarbarian", SubRaceType::NeutralBarbarian,
        "NeutralWolf", SubRaceType::NeutralWolf,
        "Elf", SubRaceType::Elf
    );

    lua.new_enum("Terrain",
        "Human", TerrainType::Human,
        "Dwarf", TerrainType::Dwarf,
        "Heretic", TerrainType::Heretic,
        "Undead", TerrainType::Undead,
        "Neutral", TerrainType::Neutral,
        "Elf", TerrainType::Elf
    );

    lua.new_enum("Ground",
        "Plain", GroundType::Plain,
        "Forest", GroundType::Forest,
        "Water", GroundType::Water,
        "Mountain", GroundType::Mountain
    );

    lua.new_enum("Resource",
        "Gold", ResourceType::Gold,
        "InfernalMana", ResourceType::InfernalMana,
        "LifeMana", ResourceType::LifeMana,
        "DeathMana", ResourceType::DeathMana,
        "RunicMana", ResourceType::RunicMana,
        "GroveMana", ResourceType::GroveMana
    );

    lua.new_enum("Monsters",
        "Weak", MonsterStrength::ZoneWeak,
        "Normal", MonsterStrength::ZoneNormal,
        "Strong", MonsterStrength::ZoneStrong
    );

    lua.new_enum("Water",
        "None", WaterType::None,
        "Lakes", WaterType::Lakes,
        "Rivers", WaterType::Rivers,
        "Islands", WaterType::Islands
    );

    lua.new_enum("Zone",
        "PlayerStart", TemplateZoneType::PlayerStart,
        "AiStart", TemplateZoneType::AiStart,
        "Treasure", TemplateZoneType::Treasure,
        "Junction", TemplateZoneType::Junction,
        "Water", TemplateZoneType::Water
    );

    lua.new_enum("Fill",
        "None", TemplateZoneFillType::None,
        "Mountain", TemplateZoneFillType::Mountain,
        "Water", TemplateZoneFillType::Water,
        "Forest", TemplateZoneFillType::Forest,
        "Plain", TemplateZoneFillType::Plain
    );

    lua.new_enum("Border",
        "Open", ZoneBorderType::Open,
        "SemiOpen", ZoneBorderType::SemiOpen,
        "Closed", ZoneBorderType::Closed,
        "Water", ZoneBorderType::Water
    );

    lua.new_enum("Item",
        "Armor", ItemType::Armor,
        "Jewel", ItemType::Jewel,
        "Weapon", ItemType::Weapon,
        "Banner", ItemType::Banner,
        "PotionBoost", ItemType::PotionBoost,
        "PotionHeal", ItemType::PotionHeal,
        "PotionRevive", ItemType::PotionRevive,
        "PotionPermanent", ItemType::PotionPermanent,
        "Scroll", ItemType::Scroll,
        "Wand", ItemType::Wand,
        "Valuable", ItemType::Valuable,
        "Orb", ItemType::Orb,
        "Talisman", ItemType::Talisman,
        "TravelItem", ItemType::TravelItem,
        "Special", ItemType::Special
    );

    lua.new_enum("Spell",
        "Attack", SpellType::Attack,
        "Lower", SpellType::Lower,
        "Heal", SpellType::Heal,
        "Boost", SpellType::Boost,
        "Summon", SpellType::Summon,
        "Fog", SpellType::Fog,
        "Unfog", SpellType::Unfog,
        "RestoreMove", SpellType::RestoreMove,
        "Invisibility", SpellType::Invisibility,
        "RemoveRod", SpellType::RemoveRod,
        "ChangeTerrain", SpellType::ChangeTerrain,
        "GiveWards", SpellType::GiveWards
    );

    lua.new_enum("Order",
        "Normal", OrderType::Normal,
        "Stand", OrderType::Stand,
        "Guard", OrderType::Guard,
        "AttackStack", OrderType::AttackStack,
        "DefendStack", OrderType::DefendStack,
        "SecureCity", OrderType::SecureCity,
        "Roam", OrderType::Roam,
        "MoveToLocation", OrderType::MoveToLocation,
        "DefendLocation", OrderType::DefendLocation,
        "Bezerk", OrderType::Bezerk,
        "DefendCity", OrderType::DefendCity
    );

    lua.new_enum("LocSize",
        "x1", LocationSize::x1,
        "x3", LocationSize::x3,
        "x5", LocationSize::x5,
        "x7", LocationSize::x7
    );

    lua.new_enum("FogSize",
        "x1", FogSize::x1,
        "x3", FogSize::x3,
        "x5", FogSize::x5,
        "x7", FogSize::x7,
        "x9", FogSize::x9,
        "x11", FogSize::x11,
        "x13", FogSize::x13,
        "x15", FogSize::x15,
        "x17", FogSize::x17,
        "x19", FogSize::x19,
        "x21", FogSize::x21,
        "x23", FogSize::x23,
        "x25", FogSize::x25,
        "x27", FogSize::x27,
        "x29", FogSize::x29,
        "x31", FogSize::x31,
        "x33", FogSize::x33,
        "x35", FogSize::x35,
        "x37", FogSize::x37,
        "x39", FogSize::x39,
        "x41", FogSize::x41,
        "x43", FogSize::x43,
        "x45", FogSize::x45,
        "x47", FogSize::x47,
        "x49", FogSize::x49
    );

    lua.new_enum("Condition",
        "Frequency", EventConditionType::Frequency,
        "EnterLocation", EventConditionType::EnterLocation,
        "EnterCity", EventConditionType::EnterCity,
        "OwnCity", EventConditionType::OwnCity,
        "KillStack", EventConditionType::KillStack,
        "OwnItem", EventConditionType::OwnItem,
        "StackOwnItem", EventConditionType::StackOwnItem,
        "Diplomacy", EventConditionType::Diplomacy,
        "Alliance", EventConditionType::Alliance,
        "LootRuin", EventConditionType::LootRuin,
        "TransformLand", EventConditionType::TransformLand,
        "VisitSite", EventConditionType::VisitSite,
        "StackToLocation", EventConditionType::StackToLocation,
        "LeaderToCity", EventConditionType::LeaderToCity,
        "ItemToLocation", EventConditionType::ItemToLocation,
        "StackExists", EventConditionType::StackExists,
        "VarInRange", EventConditionType::VarInRange,
        "OwnResource", EventConditionType::OwnResource,
        "GameMode", EventConditionType::GameMode,
        "PlayerType", EventConditionType::PlayerType,
        "VariableCmp", EventConditionType::VariableCmp,
        "Script", EventConditionType::Script
    );

    lua.new_enum("Effect",
        "Win", EventEffectType::Win,
        "CreateStack", EventEffectType::CreateStack,
        "CastSpell", EventEffectType::CastSpell,
        "CastSpellLoc", EventEffectType::CastSpellLoc,
        "ChangeOwner", EventEffectType::ChangeOwner,
        "MoveBeside", EventEffectType::MoveBeside,
        "Battle", EventEffectType::Battle,
        "EnableEvent", EventEffectType::EnableEvent,
        "GiveSpell", EventEffectType::GiveSpell,
        "GiveItem", EventEffectType::GiveItem,
        "MoveStack", EventEffectType::MoveStack,
        "Ally", EventEffectType::Ally,
        "Diplomacy", EventEffectType::Diplomacy,
        "Fog", EventEffectType::Fog,
        "RemoveMountain", EventEffectType::RemoveMountain,
        "RemoveLmark", EventEffectType::RemoveLmark,
        "ChangeObjective", EventEffectType::ChangeObjective,
        "Popup", EventEffectType::Popup,
        "ChangeOrder", EventEffectType::ChangeOrder,
        "DestroyItem", EventEffectType::DestroyItem,
        "RemoveStack", EventEffectType::RemoveStack,
        "ChangeLandmark", EventEffectType::ChangeLandmark,
        "ChangeTerrain", EventEffectType::ChangeTerrain,
        "ModifyVariable", EventEffectType::ModifyVariable
    );

    lua.new_enum("GameMode",
        "Single", GameMode::Single,
        "HotSeat", GameMode::HotSeat,
        "Network", GameMode::Network
    );

    lua.new_enum("Compare",
        "Equal", CompareMode::Equal,
        "NotEqual", CompareMode::NotEqual,
        "Greater", CompareMode::Greater,
        "GreaterOrEqual", CompareMode::GreaterOrEqual,
        "Less", CompareMode::Less,
        "LessOrEqual", CompareMode::LessOrEqual
    );

    lua.new_enum("VarMode",
        "Single", VarInRangeMode::Single,
        "And", VarInRangeMode::And,
        "Or", VarInRangeMode::Or
    );

    lua.new_enum("Popup",
        "Trigger",  PopupTarget::Trigger,
        "Affected", PopupTarget::Affected,
        "All",      PopupTarget::All
    );

    lua.new_enum("ModifyVariable",
        "Add", ModifyVariable::Add,
        "Subtract", ModifyVariable::Subtract,
        "Multiply", ModifyVariable::Multiply,
        "Divide", ModifyVariable::Divide,
        "Set", ModifyVariable::Set
    );

    lua.new_enum("LandmarkType",
        "Misc", LandmarkType::Misc,
        "Building", LandmarkType::Building,
        "Structure", LandmarkType::Structure,
        "Terrain", LandmarkType::Terrain
    );

    // clang-format on
}

template <typename T>
static T readValue(const sol::table& table,
                   const char* name,
                   T def,
                   T min = std::numeric_limits<T>::min(),
                   T max = std::numeric_limits<T>::max())
{
    return std::clamp<T>(table.get_or(name, def), min, max);
}

static std::string readString(const sol::table& table, const char* name, const std::string& def)
{
    return table.get_or(name, def);
}

static void readId(CMidgardID& id, const sol::table& table, const char* name)
{
    auto idString{readString(table, name, "g000000000")};
    CMidgardID tmpId(idString.c_str());

    if (tmpId != invalidId) {
        id = tmpId;
    }
}

template <typename T>
static void readRandomValue(RandomValue<T>& value,
                            const sol::table& table,
                            T def,
                            T min = std::numeric_limits<T>::min(),
                            T max = std::numeric_limits<T>::max())
{
    value.min = readValue(table, "min", def, min, max);
    value.max = readValue(table, "max", def, min, max);

    if (value.min > value.max) {
        std::swap(value.min, value.max);
    }
}

static void readStringSet(std::set<CMidgardID>& ids, const StringSet& stringSet)
{
    for (const auto& string : stringSet) {
        const CMidgardID unitId(string.c_str());

        if (unitId == invalidId || unitId == emptyId) {
            continue;
        }

        ids.insert(unitId);
    }
}

static void readAiPriority(AiPriority& value, const sol::table& table)
{
    const int min{static_cast<int>(AiPriority::Value::Priority0)};
    const int max{static_cast<int>(AiPriority::Value::Priority6)};
    const int dflt{(max - min) / 2};

    int priority{readValue(table, "aiPriority", dflt, min, max)};
    value.setPriority(static_cast<AiPriority::Value>(priority));
}

static void readMines(ZoneOptions& options, const sol::table& mines)
{
    auto gold = readValue(mines, "gold", 0, 0);
    if (gold) {
        options.mines[ResourceType::Gold] = gold;
    }

    auto lifeMana = readValue(mines, "lifeMana", 0, 0);
    if (lifeMana) {
        options.mines[ResourceType::LifeMana] = lifeMana;
    }

    auto deathMana = readValue(mines, "deathMana", 0, 0);
    if (deathMana) {
        options.mines[ResourceType::DeathMana] = deathMana;
    }

    auto infernalMana = readValue(mines, "infernalMana", 0, 0);
    if (infernalMana) {
        options.mines[ResourceType::InfernalMana] = infernalMana;
    }

    auto runicMana = readValue(mines, "runicMana", 0, 0);
    if (runicMana) {
        options.mines[ResourceType::RunicMana] = runicMana;
    }

    auto groveMana = readValue(mines, "groveMana", 0, 0);
    if (groveMana) {
        options.mines[ResourceType::GroveMana] = groveMana;
    }
}

static void readRequiredItem(RequiredItemInfo& item, const sol::table& table)
{
    readId(item.itemId, table, "id");
    readRandomValue<std::uint8_t>(item.amount, table, 1, 0);
}

static void readLoot(LootInfo& loot, const sol::table& table)
{
    auto itemTypes = table.get<sol::optional<decltype(loot.itemTypes)>>("itemTypes");
    if (itemTypes) {
        loot.itemTypes = itemTypes.value();
    }

    auto value = table.get<OptionalTable>("value");
    if (value.has_value()) {
        readRandomValue<std::uint32_t>(loot.value, value.value(), 0, 0);
    }

    auto itemValue = table.get<OptionalTable>("itemValue");
    if (itemValue.has_value()) {
        readRandomValue<std::uint32_t>(loot.itemValue, itemValue.value(), 0, 0);
    }

    auto items = table.get<OptionalTableArray>("items");
    if (items.has_value()) {
        loot.requiredItems.reserve(items.value().size());

        for (const auto& item : items.value()) {
            RequiredItemInfo info{};
            readRequiredItem(info, item);

            loot.requiredItems.push_back(info);
        }
    }

    auto forbiddenIds = table.get<sol::optional<StringSet>>("forbiddenIds");
    if (forbiddenIds.has_value()) {
        readStringSet(loot.forbiddenIds, forbiddenIds.value());
    }
}

static void readEquipment(StackInfo& info, sol::table table)
{
    readId(info.bannerId, table, "banner");
    readId(info.tomeId, table, "tome");
    readId(info.battle1Id, table, "battle1");
    readId(info.battle2Id, table, "battle2");
    readId(info.artifact1Id, table, "artifact1");
    readId(info.artifact2Id, table, "artifact2");
    readId(info.bootsId, table, "boots");
}

static void readLocation(LocationInfo& info, const sol::table& table)
{
    const int min{static_cast<int>(LocationSize::x1)};
    const int max{static_cast<int>(LocationSize::x7)};
    const int dflt{static_cast<int>(LocationSize::x3)};

    int size{readValue(table, "size", dflt, min, max)};
    info.size = static_cast<LocationSize>(size);
}

static void readOrder(OrderInfo& info, const sol::table& table)
{
    info.type = table.get_or("type", OrderType::Stand);
    info.targetUid = readString(table, "target", "");
}

static void readLandmark(LmarkInfo& info, const sol::table& table)
{
    auto typeIds = table.get<sol::optional<std::set<std::string>>>("typeIds");
    if (typeIds.has_value()) {
        for (const auto& s : typeIds.value()) {
            const CMidgardID id(s.c_str());
            if (id != invalidId && id != emptyId) {
                info.typeIds.insert(id);
            }
        }
    }

    auto types = table.get<sol::optional<std::set<LandmarkType>>>("landmarkTypes");
    if (types.has_value()) {
        info.landmarkTypes = types.value();
    }

    auto forbidden = table.get<sol::optional<StringSet>>("forbiddenIds");
    if (forbidden.has_value()) {
        readStringSet(info.forbiddenIds, forbidden.value());
    }

    auto sizeTable = table.get<OptionalTable>("size");
    if (sizeTable.has_value()) {
        const auto& st = sizeTable.value();

        auto minTable = st.get<OptionalTable>("min");
        if (minTable.has_value()) {
            info.minSize.x = readValue(minTable.value(), "x", 1, 1, 5);
            info.minSize.y = readValue(minTable.value(), "y", 1, 1, 5);
        }

        auto maxTable = st.get<OptionalTable>("max");
        if (maxTable.has_value()) {
            info.maxSize.x = readValue(maxTable.value(), "x", 5, 1, 5);
            info.maxSize.y = readValue(maxTable.value(), "y", 5, 1, 5);
        }
    }

    info.description = readString(table, "description", "");

    auto locTable = table.get<OptionalTable>("location");
    if (locTable.has_value()) {
        readLocation(info.location, locTable.value());
    }
    info.uid = readString(table, "uid", "");
}

static void readLandmarks(std::vector<LmarkInfo>& out,
                          const std::vector<sol::table>& tables)
{
    out.reserve(tables.size());

    for (const auto& table : tables) {
        LmarkInfo info{};
        readLandmark(info, table);
        out.push_back(info);
    }
}

static void readGroup(GroupInfo& group, const sol::table& table)
{
    auto subraceTypes = table.get<sol::optional<sol::table>>("subraceTypes");
    if (subraceTypes.has_value()) {
        for (const auto& kv : subraceTypes.value()) {
            sol::object val = kv.second;
            if (val.get_type() == sol::type::number) {
                group.subraceTypes.insert(val.as<SubRaceType>());
            } else if (val.get_type() == sol::type::string) {
                group.customSubraceUids.insert(val.as<std::string>());
            }
        }
    }

    auto value = table.get<OptionalTable>("value");
    if (value.has_value()) {
        readRandomValue<std::uint32_t>(group.value, value.value(), 0, 0);
    }

    auto loot = table.get<OptionalTable>("loot");
    if (loot.has_value()) {
        readLoot(group.loot, loot.value());
    }

    auto forbiddenIds = table.get<sol::optional<StringSet>>("forbiddenIds");
    if (forbiddenIds.has_value()) {
        readStringSet(group.forbiddenIds, forbiddenIds.value());
    }

    group.maxSlots = static_cast<std::uint8_t>(readValue<int>(table, "maxSlots", 6, 1, 6));
}

static void readStack(StackInfo& info, sol::table table)
{
    readGroup(info.groupInfo, table);
    info.owner = table.get_or("owner", RaceType::Neutral);
    sol::object subraceObj = table.get<sol::object>("subrace");
    if (subraceObj.get_type() == sol::type::number) {
        info.subrace = subraceObj.as<SubRaceType>();
    } else if (subraceObj.get_type() == sol::type::string) {
        info.customSubraceUid = subraceObj.as<std::string>();
        info.subrace = SubRaceType::Neutral;
    }
    sol::object orderObj = table.get<sol::object>("order");
    if (orderObj.valid()) {
        if (orderObj.get_type() == sol::type::table) {
            sol::table orderTable = orderObj.as<sol::table>();
            readOrder(info.order, orderTable);
        } else {
            info.order.type = orderObj.as<OrderType>();
            info.order.targetUid = "";
        }
    }
    info.name = readString(table, "name", "");
    auto units = table.get<sol::optional<StringSet>>("leaderIds");
    if (units.has_value()) {
        readStringSet(info.leaderIds, units.value());
    }
    auto modifiers = table.get<sol::optional<std::vector<std::string>>>("leaderModifiers");
    if (modifiers.has_value()) {
        for (const auto& modifier : modifiers.value()) {
            CMidgardID modifierId(modifier.c_str());

            if (modifierId == invalidId || modifierId == emptyId) {
                continue;
            }

            info.leaderModifiers.push_back(modifierId);
        }
    }
    auto equipment = table.get<OptionalTable>("equipment");
    if (equipment.has_value()) {
        readEquipment(info, equipment.value());
    }

    readAiPriority(info.aiPriority, table);

    auto locTable = table.get<OptionalTable>("location");
    if (locTable.has_value()) {
        readLocation(info.location, locTable.value());
    }
    info.uid = readString(table, "uid", "");
}

static void readStackTemplateInfo(StackTemplateInfo& info, const sol::table& table)
{
    readStack(info.stack, table);
    info.uid = readString(table, "uid", "");
}

static void readStackTemplates(std::vector<StackTemplateInfo>& out,
                               const std::vector<sol::table>& tables)
{
    out.reserve(tables.size());

    for (const auto& table : tables) {
        StackTemplateInfo info{};
        readStackTemplateInfo(info, table);
        out.push_back(info);
    }
}

static void readCity(CityInfo& city, const sol::table& table)
{
    auto garrison = table.get<OptionalTable>("garrison");
    if (garrison.has_value()) {
        readGroup(city.garrison, garrison.value());
    }

    auto stack = table.get<OptionalTable>("stack");
    if (stack.has_value()) {
        readStack(city.stack, stack.value());
    }

    city.owner = table.get_or("owner", RaceType::Neutral);
    sol::object subraceObj = table.get<sol::object>("subrace");
    if (subraceObj.get_type() == sol::type::number) {
        city.subrace = subraceObj.as<SubRaceType>();
    } else if (subraceObj.get_type() == sol::type::string) {
        city.customSubraceUid = subraceObj.as<std::string>();
        city.subrace = SubRaceType::Neutral;
    }
    city.customSubraceUid = readString(table, "customSubrace", "");
    city.tier = readValue(table, "tier", 1, 1, 5);
    city.regen = readValue(table, "regen", 0, -100, 100);
    city.growthTurn = readValue(table, "growthTurn", 0, 0, 9999);
    city.riotTurn = readValue(table, "riotTurn", 0, 0, 9999);
    readId(city.protectionId, table, "protectionId");
    city.name = readString(table, "name", "");
    city.gapMask = readValue(table, "gapMask", 0, 0, 15);
    readAiPriority(city.aiPriority, table);

    auto locTable = table.get<OptionalTable>("location");
    if (locTable.has_value()) {
        readLocation(city.location, locTable.value());
    }
    city.uid = readString(table, "uid", "");
}

static void readCities(std::vector<CityInfo>& cities, const std::vector<sol::table>& tables)
{
    cities.reserve(tables.size());

    for (auto& table : tables) {
        CityInfo info{};
        readCity(info, table);

        cities.push_back(info);
    }
}

static void readCapital(CapitalInfo& capital, const sol::table& table)
{
    auto stack = table.get<OptionalTable>("stack");
    if (stack.has_value()) {
        capital.startingStack = stack.value().get_or("create", true);
        readStack(capital.stack, stack.value());
    }

    auto garrison = table.get<OptionalTable>("garrison");
    if (garrison.has_value()) {
        readGroup(capital.garrison, garrison.value());
    }

    sol::object bonusObj = table.get<sol::object>("bonusResources");
    if (bonusObj.is<sol::table>()) {
        sol::table bonusTable = bonusObj.as<sol::table>();
        int16_t gold = bonusTable.get_or("gold", 0);
        int16_t lifeMana = bonusTable.get_or("lifeMana", 0);
        int16_t deathMana = bonusTable.get_or("deathMana", 0);
        int16_t infernalMana = bonusTable.get_or("infernalMana", 0);
        int16_t runicMana = bonusTable.get_or("runicMana", 0);
        int16_t groveMana = bonusTable.get_or("groveMana", 0);
        capital.bonusResources = Currency(gold, lifeMana, deathMana, infernalMana, runicMana,
                                          groveMana);
    }

    auto spells = table.get<sol::optional<std::set<std::string>>>("spells");
    if (spells.has_value()) {
        for (const auto& spell : spells.value()) {
            CMidgardID spellId(spell.c_str());

            if (spellId == invalidId || spellId == emptyId) {
                continue;
            }

            capital.spells.insert(spellId);
        }
    }

    auto buildings = table.get<sol::optional<std::set<std::string>>>("buildings");
    if (buildings.has_value()) {
        for (const auto& b : buildings.value()) {
            CMidgardID buildingId(b.c_str());
            if (buildingId == invalidId || buildingId == emptyId) {
                continue;
            }
            capital.buildings.insert(buildingId);
        }
    }

    capital.name = readString(table, "name", "");
    capital.gapMask = readValue(table, "gapMask", 0, 0, 15);
    auto guardianTable = table.get<OptionalTable>("guardian");
    if (guardianTable.has_value()) {
        auto gt = guardianTable.value();
        capital.guardian.create = gt.get_or("create", true);
        auto modifierIds = gt.get<sol::optional<std::vector<std::string>>>("modifierIds");
        if (modifierIds.has_value()) {
            for (const auto& idStr : modifierIds.value()) {
                CMidgardID modifierId(idStr.c_str());
                if (modifierId != invalidId && modifierId != emptyId) {
                    capital.guardian.modifierIds.push_back(modifierId);
                }
            }
        }
    }

    readAiPriority(capital.aiPriority, table);

    auto locTable = table.get<OptionalTable>("location");
    if (locTable.has_value()) {
        readLocation(capital.location, locTable.value());
    }
    capital.uid = readString(table, "uid", "");
}

static void readRuin(RuinInfo& ruin, const sol::table& table)
{
    auto guard = table.get<OptionalTable>("guard");
    if (guard.has_value()) {
        readGroup(ruin.guard, guard.value());
    }

    auto gold = table.get<OptionalTable>("gold");
    if (gold.has_value()) {
        readRandomValue<std::uint16_t>(ruin.gold, gold.value(), 0, 0, 9999);
    }

    auto loot = table.get<OptionalTable>("loot");
    if (loot.has_value()) {
        readLoot(ruin.loot, loot.value());
    }

    ruin.name = readString(table, "name", "");
    readAiPriority(ruin.aiPriority, table);

    auto locTable = table.get<OptionalTable>("location");
    if (locTable.has_value()) {
        readLocation(ruin.location, locTable.value());
    }
    ruin.uid = readString(table, "uid", "");
}

static void readRuins(std::vector<RuinInfo>& ruins, const std::vector<sol::table>& tables)
{
    ruins.reserve(tables.size());

    for (auto& table : tables) {
        RuinInfo info{};
        readRuin(info, table);

        ruins.push_back(info);
    }
}

static void readMerchant(MerchantInfo& merchant, const sol::table& table)
{
    auto loot = table.get<OptionalTable>("goods");
    if (loot.has_value()) {
        readLoot(merchant.items, loot.value());
    }

    auto guard = table.get<OptionalTable>("guard");
    if (guard.has_value()) {
        readStack(merchant.guard, guard.value());
    }

    merchant.name = readString(table, "name", "");
    merchant.description = readString(table, "description", "");
    readAiPriority(merchant.aiPriority, table);

    auto locTable = table.get<OptionalTable>("location");
    if (locTable.has_value()) {
        readLocation(merchant.location, locTable.value());
    }
    merchant.uid = readString(table, "uid", "");
}

static void readMerchants(std::vector<MerchantInfo>& merchants,
                          const std::vector<sol::table>& tables)
{
    merchants.reserve(tables.size());

    for (const auto& table : tables) {
        MerchantInfo info{};
        readMerchant(info, table);

        merchants.push_back(info);
    }
}

static void readMage(MageInfo& mage, const sol::table& table)
{
    auto guard = table.get<OptionalTable>("guard");
    if (guard.has_value()) {
        readStack(mage.guard, guard.value());
    }

    auto spellTypes = table.get<sol::optional<decltype(mage.spellTypes)>>("spellTypes");
    if (spellTypes.has_value()) {
        mage.spellTypes = spellTypes.value();
    }

    auto value = table.get<OptionalTable>("value");
    if (value.has_value()) {
        readRandomValue<std::uint32_t>(mage.value, value.value(), 0, 0);
    }

    auto spellLevels = table.get<OptionalTable>("spellLevel");
    if (spellLevels.has_value()) {
        readRandomValue<std::uint8_t>(mage.spellLevels, spellLevels.value(), 1, 1, 5);
    }

    auto spells = table.get<sol::optional<std::set<std::string>>>("spells");
    if (spells.has_value()) {
        for (const auto& spell : spells.value()) {
            CMidgardID spellId(spell.c_str());

            if (spellId == invalidId || spellId == emptyId) {
                continue;
            }

            mage.requiredSpells.insert(spellId);
        }
    }

    mage.name = readString(table, "name", "");
    mage.description = readString(table, "description", "");

    readAiPriority(mage.aiPriority, table);

    auto forbiddenIds = table.get<sol::optional<StringSet>>("forbiddenIds");
    if (forbiddenIds.has_value()) {
        readStringSet(mage.forbiddenIds, forbiddenIds.value());
    }

    auto locTable = table.get<OptionalTable>("location");
    if (locTable.has_value()) {
        readLocation(mage.location, locTable.value());
    }
    mage.uid = readString(table, "uid", "");
}

static void readMages(std::vector<MageInfo>& mages, const std::vector<sol::table>& tables)
{
    mages.reserve(tables.size());

    for (const auto& table : tables) {
        MageInfo info{};
        readMage(info, table);

        mages.push_back(info);
    }
}

static void readMercenaryUnits(std::vector<MercenaryUnitInfo>& mercenaryUnits,
                               const std::vector<sol::table>& units)
{
    for (const auto& unit : units) {
        MercenaryUnitInfo info{};

        // TODO: check if unit with specified id exists
        readId(info.unitId, unit, "id");
        // TODO: make sure minimal unit level is correct, use UnitInfo for this
        info.level = readValue(unit, "level", 1, 1, 99);
        info.unique = readValue(unit, "unique", false);

        mercenaryUnits.push_back(info);
    }
}

static void readMercenary(MercenaryInfo& mercenary, const sol::table& table)
{
    auto subraceTypes = table.get<sol::optional<sol::table>>("subraceTypes");
    if (subraceTypes.has_value()) {
        for (const auto& kv : subraceTypes.value()) {
            sol::object val = kv.second;
            if (val.get_type() == sol::type::number) {
                mercenary.subraceTypes.insert(val.as<SubRaceType>());
            } else if (val.get_type() == sol::type::string) {
                mercenary.customSubraceUids.insert(val.as<std::string>());
            }
        }
    }

    auto value = table.get<OptionalTable>("value");
    if (value.has_value()) {
        readRandomValue<std::uint32_t>(mercenary.value, value.value(), 0, 0);
    }

    auto enrollValue = table.get<OptionalTable>("enrollValue");
    if (enrollValue.has_value()) {
        readRandomValue<std::uint32_t>(mercenary.enrollValue, enrollValue.value(), 0, 0);
    }

    auto units = table.get<OptionalTableArray>("units");
    if (units.has_value()) {
        readMercenaryUnits(mercenary.requiredUnits, units.value());
    }

    auto guard = table.get<OptionalTable>("guard");
    if (guard.has_value()) {
        readStack(mercenary.guard, guard.value());
    }

    mercenary.name = readString(table, "name", "");
    mercenary.description = readString(table, "description", "");
    readAiPriority(mercenary.aiPriority, table);

    auto forbiddenIds = table.get<sol::optional<StringSet>>("forbiddenIds");
    if (forbiddenIds.has_value()) {
        readStringSet(mercenary.forbiddenIds, forbiddenIds.value());
    }

    mercenary.unique = readValue(table, "unique", true);
    mercenary.duplicate = readValue(table, "duplicate", true);

    auto locTable = table.get<OptionalTable>("location");
    if (locTable.has_value()) {
        readLocation(mercenary.location, locTable.value());
    }
    mercenary.uid = readString(table, "uid", "");
}

static void readMercenaries(std::vector<MercenaryInfo>& mercenaries,
                            const std::vector<sol::table>& tables)
{
    mercenaries.reserve(tables.size());

    for (const auto& table : tables) {
        MercenaryInfo info{};
        readMercenary(info, table);

        mercenaries.push_back(info);
    }
}

static void readResourceMarketStock(std::map<ResourceType, ResourceMarketStock>& stock,
                                    const std::vector<sol::table>& resources)
{
    for (const auto& table : resources) {
        const ResourceType resource = table.get<ResourceType>("resource");
        if (contains(stock, resource)) {
            // Ignore duplicates
            continue;
        }

        ResourceMarketStock resourceStock{};
        resourceStock.infinite = table.get_or("infinite", false);
        if (!resourceStock.infinite) {
            auto value = table.get<OptionalTable>("value");
            if (value.has_value()) {
                readRandomValue<std::uint32_t>(resourceStock.amount, value.value(), 0, 0);
            }
        }

        stock[resource] = resourceStock;
    }
}

static void readResourceMarket(ResourceMarketInfo& market, const sol::table& table)
{
    market.exchangeRates = readString(table, "exchangeRates", "");

    auto stock = table.get<OptionalTableArray>("stock");
    if (stock.has_value()) {
        readResourceMarketStock(market.stock, stock.value());
    }

    auto guard = table.get<OptionalTable>("guard");
    if (guard.has_value()) {
        readStack(market.guard, guard.value());
    }

    market.name = readString(table, "name", "");
    market.description = readString(table, "description", "");
    readAiPriority(market.aiPriority, table);
    auto locTable = table.get<OptionalTable>("location");
    if (locTable.has_value()) {
        readLocation(market.location, locTable.value());
    }
    market.uid = readString(table, "uid", "");
}

static void readResourceMarkets(std::vector<ResourceMarketInfo>& markets,
                                const std::vector<sol::table>& tables)
{
    markets.reserve(tables.size());

    for (const auto& table : tables) {
        ResourceMarketInfo info{};
        readResourceMarket(info, table);

        markets.push_back(info);
    }
}

static void readStacks(StacksInfo& stacks, const std::vector<sol::table>& tables)
{
    stacks.stackGroups.reserve(tables.size());

    for (auto& table : tables) {
        StackInfo info{};
        readStack(info, table);
        info.count = readValue(table, "count", 0, 0);

        stacks.stackGroups.push_back(info);
    }

    int stackGroupIdx = 1;
    for (auto& stackInfo : stacks.stackGroups) {
        stackInfo.groupIndex = stackGroupIdx++;
    }
}

static void readBags(BagInfo& bagInfo, const sol::table& table)
{
    auto loot = table.get<OptionalTable>("loot");
    if (loot.has_value()) {
        readLoot(bagInfo.loot, loot.value());
    }

    bagInfo.count = readValue(table, "count", 0, 0);
    readAiPriority(bagInfo.aiPriority, table);
    auto locTable = table.get<OptionalTable>("location");
    if (locTable.has_value()) {
        readLocation(bagInfo.location, locTable.value());
    }
    bagInfo.uid = readString(table, "uid", "");
}

static void readTrainers(std::vector<TrainerInfo>& trainers, const std::vector<sol::table>& tables)
{
    trainers.reserve(tables.size());

    for (const auto& table : tables) {
        TrainerInfo info{};

        auto guard = table.get<OptionalTable>("guard");
        if (guard.has_value()) {
            readStack(info.guard, guard.value());
        }

        info.name = readString(table, "name", "");
        info.description = readString(table, "description", "");
        readAiPriority(info.aiPriority, table);
        auto locTable = table.get<OptionalTable>("location");
        if (locTable.has_value()) {
            readLocation(info.location, locTable.value());
        }
        info.uid = readString(table, "uid", "");
        trainers.push_back(info);
    }
}

static std::shared_ptr<ZoneOptions> createZoneOptions(const sol::table& zone)
{
    auto options = std::make_shared<ZoneOptions>();

    options->id = readValue(zone, "id", -1, 0);
    options->type = zone.get<TemplateZoneType>("type");

    int pathWidth = readValue(zone, "pathWidth", 9, 1, 144);
    options->pathWidth = static_cast<float>(pathWidth * pathWidth);
    options->waterType = zone.get_or("waterType", WaterType::None);
    options->allowPlaceOnWater = zone.get_or("allowPlaceOnWater", true);
    options->terrainType = zone.get_or("terrainType", TerrainType::Neutral);
    options->terrainPrc = readValue(zone, "terrain", 0, 0, 100);
    options->waterPrc = readValue(zone, "water", -1, -1, 100);
    options->forestPrc = readValue(zone, "forest", -1, -1, 100);
    options->roadsPrc = readValue(zone, "roads", -1, -1, 100);

    if (options->type == TemplateZoneType::PlayerStart
        || options->type == TemplateZoneType::AiStart) {
        options->playerRace = zone.get<RaceType>("race");

        auto capital = zone.get<OptionalTable>("capital");
        if (capital.has_value()) {
            readCapital(options->capital, capital.value());
        }
    }

    TemplateZoneFillType defaultFill = (options->type == TemplateZoneType::Junction)
                                           ? TemplateZoneFillType::Mountain
                                           : TemplateZoneFillType::None;
    options->fillType = zone.get_or("fill", defaultFill);

    options->size = readValue(zone, "size", 1, 1);
    sol::object labelObj = zone.get<sol::object>("label");
    if (labelObj.get_type() == sol::type::number) {
        int num = labelObj.as<int>();
        if (num >= 0 && num <= 9) {
            options->label = '0' + num;
        }
    } else if (labelObj.get_type() == sol::type::string) {
        std::string str = labelObj.as<std::string>();
        if (!str.empty()) {
            options->label = str[0];
        }
    }
    options->borderType = zone.get_or("border", ZoneBorderType::Closed);
    if (options->borderType == ZoneBorderType::SemiOpen) {
        options->gapChance = readValue(zone, "gapChance", 50, 0, 100);
    }

    auto mines = zone.get<OptionalTable>("mines");
    if (mines.has_value()) {
        readMines(*options, mines.value());
    }

    auto cities = zone.get<OptionalTableArray>("towns");
    if (cities.has_value()) {
        readCities(options->neutralCities, cities.value());
    }

    auto ruins = zone.get<OptionalTableArray>("ruins");
    if (ruins.has_value()) {
        readRuins(options->ruins, ruins.value());
    }

    auto merchants = zone.get<OptionalTableArray>("merchants");
    if (merchants.has_value()) {
        readMerchants(options->merchants, merchants.value());
    }

    auto mages = zone.get<OptionalTableArray>("mages");
    if (mages.has_value()) {
        readMages(options->mages, mages.value());
    }

    auto mercenaries = zone.get<OptionalTableArray>("mercenaries");
    if (mercenaries.has_value()) {
        readMercenaries(options->mercenaries, mercenaries.value());
    }

    auto stacks = zone.get<OptionalTableArray>("stacks");
    if (stacks.has_value()) {
        readStacks(options->stacks, stacks.value());
    }

    sol::object bagsObj = zone.get<sol::object>("bags");
    if (bagsObj.is<sol::table>()) {
        sol::table bagsTable = bagsObj.as<sol::table>();
        // Tables array. New format
        sol::object firstElem = bagsTable[1];
        if (firstElem.is<sol::table>()) {
            auto bagsTables = bagsTable.as<std::vector<sol::table>>();
            for (const auto& bagTable : bagsTables) {
                BagInfo bagInfo;
                readBags(bagInfo, bagTable);
                options->bagGroups.push_back(bagInfo);
            }
        } else {
            // Single table. Old format
            BagInfo bagInfo;
            readBags(bagInfo, bagsTable);
            options->bagGroups.push_back(bagInfo);
        }
        int bagGroupIdx = 1;
        for (auto& bagInfo : options->bagGroups) {
            bagInfo.groupIndex = bagGroupIdx++;
        }
    }

    auto trainers = zone.get<OptionalTableArray>("trainers");
    if (trainers.has_value()) {
        readTrainers(options->trainers, trainers.value());
    }

    auto resourceMarkets = zone.get<OptionalTableArray>("resourceMarkets");
    if (resourceMarkets.has_value()) {
        readResourceMarkets(options->markets, resourceMarkets.value());
    }

    auto landmarks = zone.get<OptionalTableArray>("landmarks");
    if (landmarks.has_value()) {
        readLandmarks(options->landmarks, landmarks.value());
    }

    return options;
}

static ZoneConnection createZoneConnection(const sol::table& table,
                                           const MapTemplateContents::Zones& zones)
{
    ZoneConnection connection;

    connection.zoneFrom = readValue(table, "from", -1, 0);
    connection.zoneTo = readValue(table, "to", -1, 0);

    // [GAME-C08] assert is compiled out in release; a connection to a missing zone would
    // corrupt generation, so reject the template explicitly.
    if (zones.find(connection.zoneFrom) == zones.end()) {
        throw TemplateException("Zone connection refers to unknown zone " +
                                std::to_string(connection.zoneFrom));
    }
    if (zones.find(connection.zoneTo) == zones.end()) {
        throw TemplateException("Zone connection refers to unknown zone " +
                                std::to_string(connection.zoneTo));
    }

    auto guard = table.get<OptionalTable>("guard");
    if (guard.has_value()) {
        readStack(connection.guard, guard.value());
    }
    connection.size = readValue(table, "size", 1, 0, 144);
    connection.distance = readValue(table, "distance", 0, 0, 144);
    connection.required = readValue(table, "required", true);

    return connection;
}

static void readDiplomacyRelation(const sol::table& table, MapTemplateDiplomacy::Relation& relation)
{
    relation.raceA = table.get<RaceType>("raceA");
    relation.raceB = table.get<RaceType>("raceB");
    relation.relation = readValue<std::uint8_t>(table, "relation", 0u, 0u, 100u);
    relation.alliance = readValue(table, "alliance", false);
    relation.alwaysAtWar = readValue(table, "alwaysAtWar", false);
    relation.permanentAlliance = readValue(table, "permanentAlliance", false);

    if (relation.alliance && relation.alwaysAtWar) {
        throw TemplateException("Invalid template diplomacy relation between "
                                + std::to_string((int)relation.raceA) + " and "
                                + std::to_string((int)relation.raceB)
                                + ". Races can't be allies and always at war at the same time");
    }

    if (relation.permanentAlliance && !relation.alliance) {
        throw TemplateException("Invalid template diplomacy relation between "
                                + std::to_string((int)relation.raceA) + " and "
                                + std::to_string((int)relation.raceB)
                                + ". Races must be allies for permanent AI alliance");
    }
}

static void readDiplomacy(const std::vector<sol::table>& tables, MapTemplateDiplomacy& diplomacy)
{
    diplomacy.relations.reserve(tables.size());

    for (const auto& table : tables) {
        MapTemplateDiplomacy::Relation relation{};
        readDiplomacyRelation(table, relation);

        diplomacy.relations.push_back(relation);
    }

    const auto& relations{diplomacy.relations};
    const std::size_t total{relations.size()};
    for (std::size_t i = 0u; i < total; ++i) {
        for (std::size_t j = i + 1u; j < total; ++j) {
            const auto& relationA = relations[i];
            const auto& relationB = relations[j];

            if (relationA == relationB) {
                throw TemplateException("Duplicate diplomacy relations found. Races "
                                        + std::to_string((int)relationA.raceA) + " and "
                                        + std::to_string((int)relationA.raceB));
            }
        }
    }
}

static void readCustomSubraces(const std::vector<sol::table>& tables,
    std::vector<MapTemplatCustomSubraceInfo::CustomSubrace>& customSubraces)
{
    for (const auto& table : tables) {
        MapTemplatCustomSubraceInfo::CustomSubrace info{};
        info.uid = readString(table, "uid", ""); 
        if (info.uid.empty()) {
            continue;
        }
        info.name = readString(table, "name", "");
        info.banner = readValue(table, "banner", 4, 0, 255);
        auto units = table.get<sol::optional<std::vector<std::string>>>("subraceUnits");
        if (units.has_value()) {
            for (const auto& idStr : units.value()) {
                CMidgardID unitId(idStr.c_str());
                if (unitId != invalidId && unitId != emptyId)
                    info.subraceUnits.insert(unitId);
            }
        }
        customSubraces.push_back(info);
    }
}

static void readScenarioVariables(const std::vector<sol::table>& tables,
    std::vector<MapTemplateScenarioVariables::ScenarioVariables>& scenarioVariables)
{
    for (const auto& table : tables) {
        MapTemplateScenarioVariables::ScenarioVariables scenarioVariable{};
        scenarioVariable.name = readString(table, "name", "");
        scenarioVariable.value = readValue(table, "value", 0, -99999999, 999999999);
        scenarioVariables.push_back(scenarioVariable);
    }
}

static void readTemplateCustomParameters(std::vector<MapTemplateSettings::TemplateCustomParameter>& parameters,
                                         const std::vector<sol::table>& tables)
{
    for (const auto& table : tables) {
        MapTemplateSettings::TemplateCustomParameter parameter{};
        parameter.name = readString(table, "name", "");
        auto tableValues = table.get<sol::optional<std::vector<std::string>>>("values");
        if (tableValues.has_value()) {
            for (const auto& string : tableValues.value()) {
                const std::string value(string.c_str());

                parameter.values.push_back(value);
            }
            parameter.valueMin = 1;
            parameter.valueMax = parameter.values.size();
            parameter.valueStep = 1;
        } else {
            parameter.unit = readString(table, "unit", "");
            parameter.valueMin = readValue(table, "min", 0, -9999, 9999);
            parameter.valueMax = readValue(table, "max", 0, -9999, 9999);
            parameter.valueStep = readValue(table, "step", 1, 1, 9999);
        }
        parameter.valueDefault = readValue(table, "default", parameter.valueMin, parameter.valueMin,
                                           parameter.valueMax);

        parameters.push_back(parameter);
    }
}

static void validateCondition(const EventConditionInfo& cond, const sol::table& table)
{
    switch (cond.type) {
    case EventConditionType::EnterLocation:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (location) is required");
        }
        break;

    case EventConditionType::StackToLocation:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (stack) is required");
        }
        if (readString(table, "targetUid", "").empty()) {
            throw TemplateException("'targetUid' (location) is required");
        }
        break;

    case EventConditionType::EnterCity:
    case EventConditionType::OwnCity:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (city) is required");
        }
        break;

    case EventConditionType::KillStack:
    case EventConditionType::StackExists:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (stack) is required");
        }
        break;

    case EventConditionType::StackOwnItem:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (stack) is required");
        }
        if (readString(table, "itemId", "").empty()) {
            throw TemplateException("'itemId' is required");
        }
        break;

    case EventConditionType::OwnItem:
        if (readString(table, "itemId", "").empty()) {
            throw TemplateException("'itemId' is required");
        }
        break;

    case EventConditionType::LeaderToCity:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (stack) is required");
        }
        if (readString(table, "targetUid", "").empty()) {
            throw TemplateException("'targetUid' (city) is required");
        }
        break;

    case EventConditionType::ItemToLocation:
        if (readString(table, "itemId", "").empty()) {
            throw TemplateException("'itemId' is required");
        }
        if (readString(table, "targetUid", "").empty()) {
            throw TemplateException("'targetUid' (location) is required");
        }
        break;

    case EventConditionType::VisitSite:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (site) is required");
        }
        break;

    case EventConditionType::LootRuin:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (ruin) is required");
        }
        break;

    case EventConditionType::Diplomacy:
    case EventConditionType::Alliance:
        if (cond.raceA == RaceType::Neutral && cond.raceB == RaceType::Neutral) {
            throw TemplateException("at least one of 'raceA'/'raceB' must be a real race");
        }
        break;

    case EventConditionType::Frequency:
        if (cond.frequency < 1) {
            throw TemplateException("'frequency' must be >= 1");
        }
        break;

    case EventConditionType::VarInRange:
    case EventConditionType::VariableCmp:
        if (cond.varName1.empty()) {
            throw TemplateException("'varName1' is required");
        }
        if (cond.varMode == VarInRangeMode::And || cond.varMode == VarInRangeMode::Or) {
            if (cond.varName2.empty()) {
                throw TemplateException("'varName2' is required for varMode And/Or");
            }
        }
        break;

    case EventConditionType::Script:
        if (cond.scriptCode.empty()) {
            throw TemplateException("'scriptCode' is required");
        }
        break;

    default:
        break;
    }
}

static void readCondition(EventConditionInfo& cond, const sol::table& table)
{
    sol::object typeObj = table["type"];
    if (!typeObj.is<EventConditionType>()) {
        throw TemplateException("A event condition must have a valid 'type' field");
    }
    cond.type = typeObj.as<EventConditionType>();
    cond.uid = readString(table, "uid", "");
    cond.targetUid = readString(table, "targetUid", "");

    switch (cond.type) {
    case EventConditionType::EnterLocation:
        cond.locationUid = cond.uid;
        break;
    case EventConditionType::EnterCity:
    case EventConditionType::OwnCity:
        cond.cityUid = cond.uid;
        break;
    case EventConditionType::KillStack:
    case EventConditionType::StackExists:
    case EventConditionType::StackOwnItem:
        cond.stackUid = cond.uid;
        break;
    case EventConditionType::StackToLocation:
        cond.stackUid = cond.uid;
        cond.locationUid = cond.targetUid;
        break;
    case EventConditionType::LeaderToCity:
        cond.stackUid = cond.uid;
        cond.cityUid = cond.targetUid;
        break;
    case EventConditionType::LootRuin:
    case EventConditionType::VisitSite:
        cond.siteUid = cond.uid;
        break;
    case EventConditionType::ItemToLocation:
        cond.locationUid = cond.targetUid;
        break;
    default:
        break;
    }

    cond.frequency = readValue(table, "frequency", 1, 1, 500);
    readId(cond.itemId, table, "itemId");
    readId(cond.spellId, table, "spellId");

    cond.varName1 = readString(table, "varName1", "");
    cond.varName2 = readString(table, "varName2", "");
    cond.varMin1 = readValue(table, "varMin1", 0u);
    cond.varMin2 = readValue(table, "varMin2", 0u);
    cond.varMax1 = readValue(table, "varMax1", 0u);
    cond.varMax2 = readValue(table, "varMax2", 0u);
    cond.varMode = table.get_or("varMode", VarInRangeMode::Single);
    cond.cmpMode = table.get_or("cmpMode", CompareMode::Equal);
    cond.raceA = table.get_or("raceA", RaceType::Neutral);
    cond.raceB = table.get_or("raceB", RaceType::Neutral);
    cond.relation = readValue(table, "relation", 0, 0, 100);
    cond.ownerRace = table.get_or("ownerRace", RaceType::Neutral);
    cond.exist = table.get_or("exist", true);
    cond.gameMode = table.get_or("gameMode", GameMode::Single);
    cond.playerTypeAI = table.get_or("ai", false);
    cond.landPercent = readValue(table, "landPercent", 0, 0, 100);
    sol::object bankObj = table.get<sol::object>("bank");
    if (bankObj.is<sol::table>()) {
        sol::table bankTable = bankObj.as<sol::table>();
        int16_t gold = bankTable.get_or("gold", 0);
        int16_t lifeMana = bankTable.get_or("lifeMana", 0);
        int16_t deathMana = bankTable.get_or("deathMana", 0);
        int16_t infernalMana = bankTable.get_or("infernalMana", 0);
        int16_t runicMana = bankTable.get_or("runicMana", 0);
        int16_t groveMana = bankTable.get_or("groveMana", 0);
        cond.bank = Currency(gold, lifeMana, deathMana, infernalMana, runicMana, groveMana);
    }
    cond.greater = table.get_or("greater", false);
    cond.scriptCode = readString(table, "scriptCode", "");
    cond.scriptDesc = readString(table, "scriptDesc", "");

    auto replacements = table.get<sol::optional<std::map<std::string, std::string>>>(
        "replacements");
    if (replacements.has_value()) {
        cond.replacements = replacements.value();
    }

    validateCondition(cond, table);
}

static void validateEffect(const EventEffectInfo& eff, const sol::table& table)
{
    switch (eff.type) {
    case EventEffectType::CreateStack:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (stack template) is required");
        }
        if (readString(table, "targetUid", "").empty()) {
            throw TemplateException("'targetUid' (location) is required");
        }
        break;

    case EventEffectType::ChangeOwner:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (stack) is required");
        }
        if (!table.get<sol::optional<sol::object>>("subrace").has_value()) {
            throw TemplateException(
                "'subrace' is required (Subrace.X, \"custom_uid\", or Subrace.Custom for activator)");
        }
        break;

    case EventEffectType::ChangeOrder:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (stack) is required");
        }
        if (!table.get<sol::optional<sol::object>>("order").has_value()) {
            throw TemplateException("'order' is required");
        }
        break;

    case EventEffectType::Battle:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (stack) is required");
        }
        break;

    case EventEffectType::RemoveStack:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (stack or template) is required");
        }
        break;

    case EventEffectType::MoveBeside:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (stack) is required");
        }
        break;

    case EventEffectType::MoveStack:
        if (readString(table, "targetUid", "").empty()) {
            throw TemplateException("'targetUid' (location) is required");
        }
        break;

    case EventEffectType::Fog:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (location) is required");
        }
        if (!table.get<sol::optional<sol::object>>("races").has_value()) {
            throw TemplateException("'races' is required");
        }
        break;

    case EventEffectType::RemoveLmark:
    case EventEffectType::ChangeLandmark:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (landmark) is required");
        }
        break;

    case EventEffectType::ChangeTerrain:
    case EventEffectType::RemoveMountain:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (location) is required");
        }
        break;

    case EventEffectType::EnableEvent:
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (event name) is required");
        }
        break;

    case EventEffectType::DestroyItem:
        if (readString(table, "itemId", "").empty()) {
            throw TemplateException("'itemId' is required");
        }
        break;

    case EventEffectType::GiveItem:
        if (readString(table, "itemId", "").empty()) {
            throw TemplateException("'itemId' is required");
        }
        break;

    case EventEffectType::GiveSpell:
    case EventEffectType::CastSpell:
        if (readString(table, "spellId", "").empty()) {
            throw TemplateException("'spellId' is required");
        }
        break;
    case EventEffectType::CastSpellLoc:
        if (readString(table, "spellId", "").empty()) {
            throw TemplateException("'spellId' is required");
        }
        if (readString(table, "uid", "").empty()) {
            throw TemplateException("'uid' (location) is required");
        }
        break;

    case EventEffectType::ModifyVariable:
        if (readString(table, "varName", "").empty()) {
            throw TemplateException("'varName' is required");
        }
        break;

    case EventEffectType::Win:
        break;

    default:
        break;
    }
}

static void readEffect(EventEffectInfo& eff, const sol::table& table)
{
    sol::object typeObj = table["type"];
    if (!typeObj.is<EventEffectType>()) {
        throw TemplateException("A event effect must have a valid 'type' field");
    }
    eff.type = typeObj.as<EventEffectType>();

    eff.uid = readString(table, "uid", "");
    eff.targetUid = readString(table, "targetUid", "");
    switch (eff.type) {
    case EventEffectType::CreateStack:
        eff.stackTemplateUid = eff.uid;
        eff.locationUid = eff.targetUid;
        break;
    case EventEffectType::ChangeOwner:
    case EventEffectType::ChangeOrder:
    case EventEffectType::RemoveStack:
    case EventEffectType::MoveBeside:
    case EventEffectType::Battle:
        eff.stackUid = eff.uid;
        break;
    case EventEffectType::MoveStack:
        eff.stackUid = eff.uid;
        eff.locationUid = eff.targetUid;
        break;
    case EventEffectType::Fog:
    case EventEffectType::RemoveMountain:
    case EventEffectType::ChangeTerrain:
    case EventEffectType::CastSpellLoc:
        eff.locationUid = eff.uid;
        break;
    case EventEffectType::RemoveLmark:
    case EventEffectType::ChangeLandmark:
        eff.landmarkUid = eff.uid;
        break;
    case EventEffectType::EnableEvent:
        eff.idEvent = eff.uid;
        break;
    default:
        break;
    }
    readId(eff.itemId, table, "itemId");
    readId(eff.spellId, table, "spellId");
    sol::object subraceObj = table.get<sol::object>("subrace");
    if (subraceObj.valid()) {
        if (subraceObj.get_type() == sol::type::number) {
            eff.subrace = subraceObj.as<SubRaceType>();
            eff.subraceUid.clear();
        } else if (subraceObj.get_type() == sol::type::string) {
            eff.subraceUid = subraceObj.as<std::string>();
            eff.subrace = SubRaceType::Custom;
        }
    }
    eff.animation = table.get_or("animation", true);
    auto typeIds = table.get<sol::optional<std::set<std::string>>>("typeIds");
    if (typeIds.has_value()) {
        for (const auto& s : typeIds.value()) {
            const CMidgardID id(s.c_str());
            if (id != invalidId && id != emptyId) {
                eff.landmarkTypeIds.insert(id);
            }
        }
    }
    auto landmarkTypes = table.get<sol::optional<std::set<LandmarkType>>>("landmarkTypes");
    if (landmarkTypes.has_value()) {
        eff.landmarkTypes = landmarkTypes.value();
    }
    auto forbiddenIds = table.get<sol::optional<StringSet>>("forbiddenIds");
    if (forbiddenIds.has_value()) {
        readStringSet(eff.landmarkForbiddenIds, forbiddenIds.value());
    }
    eff.race = table.get_or("race", RaceType::Neutral);
    eff.raceA = table.get_or("raceA", RaceType::Neutral);
    eff.raceB = table.get_or("raceB", RaceType::Neutral);
    eff.relation = readValue(table, "relation", 0u, 0u, 100u);
    eff.alwaysAtWar = table.get_or("alwaysAtWar", false);
    eff.permanentAlliance = table.get_or("permanentAlliance", false);
    eff.objective = readString(table, "objective", "");
    eff.popupText = readString(table, "popupText", "");
    eff.music = readString(table, "music", "");
    eff.sound = readString(table, "sound", "");
    eff.image = readString(table, "image", "");
    eff.image2 = readString(table, "image2", "");
    eff.leftSide = table.get_or("leftSide", false);
    eff.portrait = table.get_or("portrait", false);
    eff.popupTarget = table.get_or("popupTarget", PopupTarget::Trigger);
    eff.toCapital = table.get_or("toCapital", false);
    eff.order = table.get_or("order", OrderType::Stand);
    eff.terrain = table.get_or("terrain", TerrainType::Neutral);
    eff.radius = readValue(table, "radius", 1u, 1u, 144u);
    if (!eff.image.empty()) {
        std::transform(eff.image.begin(), eff.image.end(), eff.image.begin(), ::toupper);
    }
    if (!eff.image2.empty()) {
        std::transform(eff.image2.begin(), eff.image2.end(), eff.image2.begin(), ::toupper);
    }
    eff.fogSize = readValue(table, "fogSize", FogSize::x1, FogSize::x1, FogSize::x49);
    eff.enable = table.get_or("enable", true);
    eff.varName = readString(table, "varName", "");
    eff.operation = table.get_or("operation", ModifyVariable::Set);
    eff.value = readValue(table, "value", 0);
    eff.moveTrigger = table.get_or("moveTrigger", true);
    eff.triggerOnly = table.get_or("triggerOnly", false);
    eff.firstOnly = table.get_or("firstOnly", false);

    auto racesList = table.get<sol::optional<std::vector<RaceType>>>("races");
    if (racesList.has_value()) {
        eff.races.insert(racesList.value().begin(), racesList.value().end());
    }

    validateEffect(eff, table);
}

static void readEvents(const std::vector<sol::table>& tables, std::vector<EventInfo>& events)
{
    std::size_t eventIndex = 0;
    for (const auto& eventTable : tables) {
        ++eventIndex;

        EventInfo info;

        info.name = readString(eventTable, "name", "");
        if (info.name.empty()) {
            throw TemplateException("Event #" + std::to_string(eventIndex)
                                    + ": 'name' is required");
        }

        info.enabled = eventTable.get_or("enabled", true);
        info.occurOnce = eventTable.get_or("occurOnce", true);
        info.chance = readValue(eventTable, "chance", 100, 0, 100);

        auto racesList = eventTable.get<sol::optional<std::vector<RaceType>>>("races");
        if (racesList.has_value()) {
            info.races.insert(racesList.value().begin(), racesList.value().end());
        }

        auto targetRacesList = eventTable.get<sol::optional<std::vector<RaceType>>>("targetRaces");
        if (targetRacesList.has_value()) {
            info.targetRaces.insert(targetRacesList.value().begin(), targetRacesList.value().end());
        }

        auto condTable = eventTable.get<OptionalTableArray>("conditions");
        if (condTable.has_value()) {
            std::size_t condIndex = 0;
            for (const auto& condEntry : condTable.value()) {
                ++condIndex;
                EventConditionInfo cond;
                try {
                    readCondition(cond, condEntry);
                } catch (const TemplateException& e) {
                    throw TemplateException("Event '" + info.name + "', condition #"
                                            + std::to_string(condIndex) + ": " + e.what());
                }
                info.conditions.push_back(cond);
            }
        }

        if (info.conditions.empty()) {
            throw TemplateException("Event '" + info.name
                                    + "': at least one condition is required");
        }

        auto effTable = eventTable.get<OptionalTableArray>("effects");
        if (effTable.has_value()) {
            std::size_t effIndex = 0;
            for (const auto& effEntry : effTable.value()) {
                ++effIndex;
                EventEffectInfo eff;
                try {
                    readEffect(eff, effEntry);
                } catch (const TemplateException& e) {
                    throw TemplateException("Event '" + info.name + "', effect #"
                                            + std::to_string(effIndex) + ": " + e.what());
                }
                info.effects.push_back(eff);
            }
        }

        if (info.effects.empty()) {
            throw TemplateException("Event '" + info.name + "': at least one effect is required");
        }

        events.push_back(info);
    }
}

static void readContents(MapTemplate& mapTemplate, const sol::table& contentsTable)
{
    MapTemplateContents& contents = mapTemplate.contents;

    std::vector<sol::table> zones = contentsTable.get<std::vector<sol::table>>("zones");
    for (auto& table : zones) {
        auto options{createZoneOptions(table)};
        contents.zones[options->id] = options;
    }

    auto maxPlayers = readValue(contentsTable, "maxPlayers", 0, 0, 4);
    if (maxPlayers > 0) {
        mapTemplate.settings.maxPlayers = maxPlayers;
    }

    const auto startingZones{
        std::count_if(contents.zones.begin(), contents.zones.end(), [](const auto& it) {
            auto& zoneOptions{it.second};
            return zoneOptions->type == TemplateZoneType::PlayerStart
                   || zoneOptions->type == TemplateZoneType::AiStart;
        })};

    // Make sure playable races count matches number of player or ai starting zones
    if (mapTemplate.settings.maxPlayers < startingZones) {
        throw TemplateException("Invalid template contents: " + std::to_string(startingZones)
                                + " starting zones, but only "
                                + std::to_string(mapTemplate.settings.maxPlayers)
                                + " players allowed");
    }

    std::vector<sol::table> connections = contentsTable.get<std::vector<sol::table>>("connections");
    for (auto& table : connections) {
        contents.connections.push_back(createZoneConnection(table, contents.zones));
    }

    // Populate zone connections
    for (auto& connection : contents.connections) {
        const auto zoneFromId{connection.zoneFrom};
        const auto zoneToId{connection.zoneTo};

        auto zoneFrom = contents.zones.find(zoneFromId);
        assert(zoneFrom != contents.zones.end());

        auto zoneTo = contents.zones.find(zoneToId);
        assert(zoneTo != contents.zones.end());

        zoneFrom->second->connections.push_back(zoneToId);
        zoneTo->second->connections.push_back(zoneFromId);
    }

    auto diplomacyTable = contentsTable.get<OptionalTableArray>("diplomacy");
    if (diplomacyTable.has_value()) {
        readDiplomacy(diplomacyTable.value(), contents.diplomacy);
    }

    auto customSubracesTables = contentsTable.get<OptionalTableArray>("customSubraces");
    if (customSubracesTables.has_value()) {
        readCustomSubraces(customSubracesTables.value(), contents.customSubraces.customSubraces);
    }

    auto scenarioVariablesTable = contentsTable.get<OptionalTableArray>("scenarioVariables");
    if (scenarioVariablesTable.has_value()) {
        readScenarioVariables(scenarioVariablesTable.value(), contents.scenarioVariables.scenarioVariables);
    }

    auto stackTemplatesTable = contentsTable.get<OptionalTableArray>("stackTemplates");
    if (stackTemplatesTable.has_value()) {
        readStackTemplates(mapTemplate.contents.stackTemplates.stackTemplates, stackTemplatesTable.value());
    }

    auto events = contentsTable.get<OptionalTableArray>("events");
    if (events.has_value()) {
        readEvents(events.value(), contents.events);
    }

    auto units = contentsTable.get<sol::optional<StringSet>>("forbiddenUnits");
    if (units.has_value()) {
        mapTemplate.settings.forbiddenUnits.clear();
        readStringSet(mapTemplate.settings.forbiddenUnits, units.value());
    }

    auto items = contentsTable.get<sol::optional<StringSet>>("forbiddenItems");
    if (items.has_value()) {
        mapTemplate.settings.forbiddenItems.clear();
        readStringSet(mapTemplate.settings.forbiddenItems, items.value());
    }

    auto spells = contentsTable.get<sol::optional<StringSet>>("forbiddenSpells");
    if (spells.has_value()) {
        mapTemplate.settings.forbiddenSpells.clear();
        readStringSet(mapTemplate.settings.forbiddenSpells, spells.value());
    }

    auto lmarks = contentsTable.get<sol::optional<StringSet>>("forbiddenLandmarks");
    if (lmarks.has_value()) {
        mapTemplate.settings.forbiddenLandmarks.clear();
        readStringSet(mapTemplate.settings.forbiddenLandmarks, lmarks.value());
    }

    auto waterType = contentsTable.get<sol::optional<WaterType>>("waterType");
    if (waterType.has_value()) {
        mapTemplate.settings.waterType = waterType.value();
    }

    auto water = readValue(contentsTable, "water", -1, -1, 100);
    if (water >= 0) {
        mapTemplate.settings.water = water;
    }

    auto roads = readValue(contentsTable, "roads", -1, -1, 100);
    if (roads >= 0) {
        mapTemplate.settings.roads = roads;
    }

    auto forest = readValue(contentsTable, "forest", -1, -1, 100);
    if (forest >= 0) {
        mapTemplate.settings.forest = forest;
    }

    auto startingGold = readValue(contentsTable, "startingGold", -1, -1, 9999);
    if (startingGold >= 0) {
        mapTemplate.settings.startingGold = startingGold;
    }

    auto startingNativeMana = readValue(contentsTable, "startingNativeMana", -1, -1, 9999);
    if (startingNativeMana >= 0) {
        mapTemplate.settings.startingNativeMana = startingNativeMana;
    }

    auto maxUnit = readValue(contentsTable, "maxUnit", 1, 1, 10);
    if (maxUnit >= 2) {
        mapTemplate.settings.maxUnit = maxUnit;
    }

    auto maxSpell = readValue(contentsTable, "maxSpell", -1, -1, 5);
    if (maxSpell >= 0) {
        mapTemplate.settings.maxSpell = maxSpell;
    }

    auto maxLeader = readValue(contentsTable, "maxLeader", 0, 0, 99);
    if (maxLeader >= 1) {
        mapTemplate.settings.maxLeader = maxLeader;
    }

    auto maxCity = readValue(contentsTable, "maxCity", 0, 0, 5);
    if (maxCity >= 1) {
        mapTemplate.settings.maxCity = maxCity;
    }

    auto startingLevel = readValue(contentsTable, "startingLevel", 0, 0, 99);
    if (startingLevel >= 1) {
        mapTemplate.settings.startingLevel = startingLevel;
    }
}

static void readSettings(MapTemplateSettings& settings, const sol::state& lua)
{
    // There must be a 'template' table
    auto templateTable = lua.get<OptionalTable>("template");
    if (!templateTable.has_value()) {
        throw TemplateException("Not a Disciples 2 scenario template");
    }

    const sol::table& table = templateTable.value();

    // There must be a 'getContents' function inside 'template' table
    auto object = table.get<sol::optional<sol::object>>("getContents");
    if (!object.has_value()) {
        throw TemplateException("Template does not have 'getContents' function");
    }

    if (object.value().get_type() != sol::type::function) {
        throw TemplateException("'getContents' must be a function in 'template' table");
    }

    // Other fields are optional, but nice to have
    settings.name = readString(table, "name", "default name");
    settings.description = readString(table, "description", "default description");
    settings.maxPlayers = readValue(table, "maxPlayers", 1, 1, 4);
    settings.sizeMin = readValue(table, "minSize", 48, 48, 144);
    settings.sizeMax = readValue(table, "maxSize", 48, 48, 144);
    // Keep maximum scenario size greater or equal minimum and within bounds
    settings.sizeMax = std::clamp(settings.sizeMax, std::min(settings.sizeMin, 144), 144); // [GAME-C13]

    settings.roads = readValue(table, "roads", 100, 0, 100);
    settings.startingGold = readValue(table, "startingGold", 0, 0, 9999);
    settings.startingNativeMana = readValue(table, "startingNativeMana", 0, 0, 9999);
    settings.forest = readValue(table, "forest", 0, 0, 100);

    settings.waterType = table.get_or("waterType", WaterType::None);
    settings.water = readValue(table, "water", 0, 0, 100);

    settings.maxUnit = readValue(table, "maxUnit", 5, 2, 10);
    settings.maxSpell = readValue(table, "maxSpell", 5, 0, 5);
    settings.maxLeader = readValue(table, "maxLeader", 99, 1, 99);
    settings.maxCity = readValue(table, "maxCity", 5, 1, 5);
    settings.startingLevel = readValue(table, "startingLevel", 1, 1, 99);

    settings.iterations = readValue(table, "iterations", 0, 0, 1000000);

    auto parameters = table.get<OptionalTableArray>("customParameters");
    if (parameters.has_value()) {
        readTemplateCustomParameters(settings.parameters, parameters.value());
    }

    auto units = table.get<sol::optional<StringSet>>("forbiddenUnits");
    if (units.has_value()) {
        readStringSet(settings.forbiddenUnits, units.value());
    }

    auto items = table.get<sol::optional<StringSet>>("forbiddenItems");
    if (items.has_value()) {
        readStringSet(settings.forbiddenItems, items.value());
    }

    auto spells = table.get<sol::optional<StringSet>>("forbiddenSpells");
    if (spells.has_value()) {
        readStringSet(settings.forbiddenSpells, spells.value());
    }

    auto landmarks = table.get<sol::optional<StringSet>>("forbiddenLandmarks");
    if (landmarks.has_value()) {
        readStringSet(settings.forbiddenLandmarks, landmarks.value());
    }
}

MapTemplateSettings readTemplateSettings(const std::filesystem::path& templatePath, sol::state& lua)
{
    std::string code{readFile(templatePath)};

    // Execute script
    auto result = lua.safe_script(code, [](lua_State*, sol::protected_function_result pfr) {
        return pfr;
    });

    if (!result.valid()) {
        const sol::error err = result;

        throw TemplateException(err.what());
    }

    MapTemplateSettings settings{};
    readSettings(settings, lua);

    return settings;
}

void readTemplateContents(MapTemplate& mapTemplate, sol::state& lua)
{
    // There must be a 'template' table
    auto templateTable = lua.get<OptionalTable>("template");
    if (!templateTable.has_value()) {
        throw TemplateException("Not a Disciples 2 scenario template");
    }

    const sol::table& table = templateTable.value();

    // There must be a 'getContents' function inside 'template' table
    auto object = table.get<sol::optional<sol::object>>("getContents");
    if (!object.has_value()) {
        throw TemplateException("Template does not have 'getContents' function");
    }

    if (object.value().get_type() != sol::type::function) {
        throw TemplateException("'getContents' must be a function in 'template' table");
    }

    auto getContents = object.value().as<sol::protected_function>();

    auto result = getContents(mapTemplate.settings.races, mapTemplate.settings.size,
                              mapTemplate.settings.parametersValues);

    if (result.valid()) {
        sol::table contents = result;
        readContents(mapTemplate, contents);
    } else {
        sol::error err = result;
        throw TemplateException(std::string("Could not get template contents: ") + err.what());
    }
}

} // namespace rsg
