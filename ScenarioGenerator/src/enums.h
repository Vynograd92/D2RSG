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

#pragma once

namespace rsg {

// Same as LRace.dbf
enum class RaceType
{
    Human,
    Undead,
    Heretic,
    Dwarf,
    Neutral,
    Elf,
    // Special case for scenario generator
    Random,
};

// Same as LSubRace.dbf
enum class SubRaceType
{
    Custom,
    Human,
    Undead,
    Heretic,
    Dwarf,
    Neutral,
    NeutralHuman,
    NeutralElf,
    NeutralGreenSkin,
    NeutralDragon,
    NeutralMarsh,
    NeutralWater,
    NeutralBarbarian,
    NeutralWolf,
    Elf,
};

// Same as LTerrain.dbf
enum class TerrainType
{
    Human = 1,
    Dwarf,
    Heretic,
    Undead,
    Neutral,
    Elf,
};

// Same as LGround.dbf
enum class GroundType
{
    Plain = 0,
    Forest = 1,
    Water = 3,
    Mountain = 4,
};

// Same as LRes.dbf, but human-readable
enum class ResourceType
{
    Gold,         // L_GOLD
    InfernalMana, // L_RED
    LifeMana,     // L_YELLOW
    DeathMana,    // L_ORANGE
    RunicMana,    // L_WHITE
    GroveMana,    // L_BLUE
    Total,        // Utility use only
};

// Same as LmagItm.dbf
enum class ItemType
{
    Armor,
    Jewel,
    Weapon,
    Banner,
    PotionBoost,
    PotionHeal,
    PotionRevive,
    PotionPermanent,
    Scroll,
    Wand,
    Valuable,
    Orb,
    Talisman,
    TravelItem,
    Special
};

// Same as Lspell.dbf
enum class SpellType
{
    Attack,
    Lower,
    Heal,
    Boost,
    Summon,
    Fog = 6,
    Unfog,
    RestoreMove,
    Invisibility,
    RemoveRod,
    ChangeTerrain,
    GiveWards,
};

// Same as LUnitC.dbf
enum class UnitType
{
    Soldier,
    Noble,
    Leader,
    Summon = 4,
    Illusion,
    Guardian = 8
};

// Same as LAttC.dbf
enum class AttackType
{
    Damage = 1,
    Drain,
    Paralyze,
    Heal = 6,
    Fear,
    BoostDamage,
    Petrify,
    LowerDamage,
    LowerIni,
    Poison,
    Frostbite,
    Revive,
    DrainOverflow,
    Cure,
    Summon,
    DrainLevel,
    GiveAttack,
    Doppelganger,
    TransformSelf,
    TransformOther,
    Blister,
    BestowWards,
    Shatter,
};

// Same as LAttR.dbf
enum class ReachType
{
    All = 1,
    Any,
    Adjacent,
};

// Same as LOrder.dbf
enum class OrderType
{
    Normal = 1,
    Stand = 2,
    Guard = 3,
    AttackStack = 4,
    DefendStack = 5,
    SecureCity = 6,
    Roam = 7,
    MoveToLocation = 8,
    DefendLocation = 9,
    Bezerk = 10,
    Assist = 11,
    Steal = 13,
    DefendCity = 14,
};

// Same as LLMCat.dbf
enum class LandmarkType
{
    Misc,
    Building,
    Structure,
    Terrain,
};

// Same as LDiff.dbf
enum class DifficultyType
{
    Easy,
    Average,
    Hard,
    VeryHard,
};

// Stack view and movement direction
enum class Facing
{
    Southwest,
    West,
    Northwest,
    North,
    Northeast,
    East,
    Southeast,
    South,
};

// Internal generator use only
enum class MapFormat
{
    MidFile,
    Rote,
};

// Internal generator use only
enum class TileType
{
    Free,     // Tile is free
    Possible, // Tile is possibly blocked or free
    Blocked,  // Tile is blocked
    Used,     // Tile is in use
};

// Internal generator use only
enum class TemplateZoneType
{
    PlayerStart,
    AiStart,
    Treasure,
    Junction,
    Water,
};

enum class TemplateZoneFillType
{
    None,
    Mountain,
    Water,
    Forest,
    Plain,
};

enum class ZoneBorderType
{
    Open,     // Zone has no impassable borders
    SemiOpen, // Zone has some impassable borders which are not tight enough and have random
              // entrances
    Closed,   // Zone has impassable borders around it. Connection with another zone is needed to
              // create an entrance
    Water,    // Zone has water borders around it
};

// Internal generator use only
enum class MonsterStrength
{
    Random = -2,
    ZoneWeak,
    ZoneNormal,
    ZoneStrong,
    GlobalWeak,
    GlobalNormal,
    GlobalStrong,
};

// Internal generator use only
enum class WaterType
{
    None = 0,
    Lakes,
    Rivers,
    Islands,
};

enum class LocationSize
{
    x1 = 0, // 1x1
    x3 = 1, // 3x3
    x5 = 2, // 5x5
    x7 = 3, // 7x7
};

enum class FogSize
{
    x1 = 0, // 1x1
    x3 = 1, // 3x3
    x5 = 2, // 5x5
    x7 = 3, // 7x7
    x9 = 4, // 9x9
    x11 = 5, // 11x11
    x13 = 6, // 13x13
    x15 = 7, // 15x15
    x17 = 8, // 17x17
    x19 = 9, // 19x19
    x21 = 10, // 21x21
    x23 = 11, // 23x23
    x25 = 12, // 25x25
    x27 = 13, // 27x27
    x29 = 14, // 29x29
    x31 = 15, // 31x31
    x33 = 16, // 33x33
    x35 = 17, // 35x35
    x37 = 18, // 37x37
    x39 = 19, // 39x39
    x41 = 20, // 41x41
    x43 = 21, // 43x43
    x45 = 22, // 45x45
    x47 = 23, // 47x47
    x49 = 24, // 49x49
};

// Same as LEvCond.dbf
enum class EventConditionType
{
    None = -1,
    Frequency = 0,
    EnterLocation = 2,
    EnterCity,
    OwnCity,
    KillStack,
    OwnItem,
    StackOwnItem,
    Diplomacy,
    Alliance,
    LootRuin,
    TransformLand,
    VisitSite,
    StackToLocation = 14,
    LeaderToCity,
    ItemToLocation,
    StackExists,
    VarInRange,
    OwnResource,
    GameMode,
    PlayerType,
    VariableCmp,
    Script,
};

// Same as LEvEffct.dbf
enum class EventEffectType
{
    None = -1,
    Win = 0,
    CreateStack,
    CastSpell,
    CastSpellLoc,
    ChangeOwner,
    MoveBeside,
    Battle,
    EnableEvent,
    GiveSpell,
    GiveItem,
    MoveStack,
    Ally,
    Diplomacy,
    Fog,
    RemoveMountain,
    RemoveLmark,
    ChangeObjective,
    Popup,
    ChangeOrder,
    DestroyItem,
    RemoveStack,
    ChangeLandmark,
    ChangeTerrain,
    ModifyVariable,
};

enum class GameMode
{
    Single = 0,
    HotSeat = 1,
    Network = 2,
};

enum class CompareMode
{
    Equal = 0,          // ==
    NotEqual = 1,       // !=
    Greater = 2,        // >
    GreaterOrEqual = 3, // >=
    Less = 4,           // <
    LessOrEqual = 5,    // <=
};

enum class VarInRangeMode
{
    Single = 0,         // only first variable
    And = 1,            // both variables with AND
    Or = 2,             // both variables with OR
};

enum class PopupTarget
{
    Trigger = 0,        // TRI
    Affected,           // AFF
    All,                // ALL
};

enum class ModifyVariable
{
    Add = 0,
    Subtract = 1,
    Multiply = 2,
    Divide = 3,
    Set = 4,
};

} // namespace rsg
