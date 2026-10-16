#include "event.h"
#include "currency.h"
#include "enums.h"
#include "mapgenerator.h"
#include "serializer.h"
#include <iostream>

namespace rsg {

MidEvent::MidEvent(const CMidgardID& id)
    : ScenarioObject(id)
{ }

void MidEvent::serialize(Serializer& serializer, const Map& scenario) const
{
    serializer.enterRecord();

    // Event ID
    serializer.serialize("ID", objectId);

    // Name
    serializer.serialize("NAME_TXT", name.c_str());

    // Event category is absent in the reference format, so we don't write it

    // Race flags
    serializer.serialize("HUMAN", races.count(RaceType::Human) > 0);
    serializer.serialize("DWARF", races.count(RaceType::Dwarf) > 0);
    serializer.serialize("UNDEAD", races.count(RaceType::Undead) > 0);
    serializer.serialize("HERETIC", races.count(RaceType::Heretic) > 0);
    serializer.serialize("NEUTRAL", races.count(RaceType::Neutral) > 0);
    serializer.serialize("ELF", races.count(RaceType::Elf) > 0);

    // VER* flags (target races)
    serializer.serialize("VERHUMAN", targetRaces.count(RaceType::Human) > 0);
    serializer.serialize("VERDWARF", targetRaces.count(RaceType::Dwarf) > 0);
    serializer.serialize("VERUNDEAD", targetRaces.count(RaceType::Undead) > 0);
    serializer.serialize("VERHERETIC", targetRaces.count(RaceType::Heretic) > 0);
    serializer.serialize("VERNEUTRAL", targetRaces.count(RaceType::Neutral) > 0);
    serializer.serialize("VERELF", targetRaces.count(RaceType::Elf) > 0);

    // Flags
    serializer.serialize("ENABLED", enabled);
    serializer.serialize("OCCUR_ONCE", occurOnce);

    // CHANCE: 4 bytes (uint32)
    serializer.serialize("CHANCE", static_cast<std::uint32_t>(chance));

    // ORDER: 4 bytes
    serializer.serialize("ORDER", static_cast<std::uint32_t>(0));

    // Conditions
    serializer.serialize("COND_QTY", static_cast<std::uint32_t>(conditions.size()));
    for (const auto& cond : conditions) {
        serializer.serialize("CATEGORY", static_cast<std::uint32_t>(cond.type));
        switch (cond.type) {
        case EventConditionType::PlayerType:
            serializer.serialize("AI", cond.playerTypeAI);
            break;

        case EventConditionType::Alliance:
            serializer.serialize("ID_PLAYER1", cond.playerId1);
            serializer.serialize("ID_PLAYER2", cond.playerId2);
            break;

        case EventConditionType::StackToLocation:
            serializer.serialize("ID_STACK", cond.stackId);
            serializer.serialize("ID_LOC", cond.locationId);
            break;

        case EventConditionType::KillStack:
            serializer.serialize("ID_STACK", cond.stackId);
            break;

        case EventConditionType::OwnResource: {
            serializer.serialize("BANK", cond.bank);
            serializer.serialize("GRE", cond.greater);
            break;
        }

        case EventConditionType::EnterCity:
            serializer.serialize("ID_CITY", cond.cityId);
            break;

        case EventConditionType::LeaderToCity:
            serializer.serialize("ID_STACK", cond.stackId);
            serializer.serialize("ID_CITY", cond.cityId);
            break;

        case EventConditionType::VariableCmp:
            serializer.serialize("VAR1", static_cast<std::uint32_t>(cond.varIndex1));
            serializer.serialize("VAR2", static_cast<std::uint32_t>(cond.varIndex2));
            serializer.serialize("CMP", static_cast<std::uint32_t>(cond.cmpMode));
            break;

        case EventConditionType::OwnCity:
            serializer.serialize("ID_CITY", cond.cityId);
            break;

        case EventConditionType::EnterLocation:
            serializer.serialize("ID_LOC", cond.locationId);
            break;

        case EventConditionType::LootRuin:
            serializer.serialize("ID_RUIN", cond.siteId);
            break;

        case EventConditionType::StackOwnItem:
            serializer.serialize("TYPE_ITEM", cond.itemId);
            serializer.serialize("ID_STACK", cond.stackId);
            break;

        case EventConditionType::Script:
            serializer.serialize("CODE_LEN", static_cast<std::uint32_t>(cond.scriptCode.size()));
            serializer.serialize("CODE", cond.scriptCode.c_str());
            serializer.serialize("DESCR_LEN", static_cast<std::uint32_t>(cond.scriptDesc.size()));
            serializer.serialize("DESCR", cond.scriptDesc.c_str());
            break;

        case EventConditionType::StackExists:
            serializer.serialize("ID_STACK", cond.stackId);
            serializer.serialize("MISC_INT", static_cast<std::uint32_t>(!cond.exist));
            break;

        case EventConditionType::Frequency:
            serializer.serialize("FREQUENCY", static_cast<std::uint32_t>(cond.frequency));
            break;

        case EventConditionType::OwnItem:
            serializer.serialize("TYPE_ITEM", cond.itemId);
            break;

        case EventConditionType::Diplomacy:
            serializer.serialize("ID_PLAYER1", cond.playerId1);
            serializer.serialize("ID_PLAYER2", cond.playerId2);
            serializer.serialize("DIPLOMACY", static_cast<std::uint32_t>(cond.relation));
            break;

        case EventConditionType::GameMode:
            serializer.serialize("MODE", static_cast<std::uint32_t>(cond.gameMode));
            break;

        case EventConditionType::VarInRange:
            serializer.serialize("MISC_INT", cond.varIndex1);
            serializer.serialize("MISC_INT2", cond.varMin1);
            serializer.serialize("MISC_INT3", cond.varMax1);
            serializer.serialize("MISC_INT4", cond.varIndex2);
            serializer.serialize("MISC_INT5", cond.varMin2);
            serializer.serialize("MISC_INT6", cond.varMax2);
            serializer.serialize("MISC_INT7", static_cast<std::uint32_t>(cond.varMode));
            break;

        case EventConditionType::VisitSite:
            serializer.serialize("ID_SITE", cond.siteId);
            break;

        case EventConditionType::TransformLand:
            serializer.serialize("PCT_LAND", static_cast<std::uint32_t>(cond.landPercent));
            break;

        case EventConditionType::ItemToLocation:
            serializer.serialize("TYPE_ITEM", cond.itemId);
            serializer.serialize("ID_LOC", cond.locationId);
            break;
        }
    }

    // Effects
    serializer.serialize("EFFECT_QTY", static_cast<std::uint32_t>(effects.size()));
    uint32_t effectIndex = 0;
    for (const auto& eff : effects) {
        serializer.serialize("CATEGORY", static_cast<std::uint32_t>(eff.type));
        serializer.serialize("NUM", effectIndex);
        switch (eff.type) {
        case EventEffectType::Win:
            serializer.serialize("WIN_SCEN", eff.winScenario);
            serializer.serialize("ID_PLAYER1", eff.playerId1);
            break;

        case EventEffectType::CreateStack:
            serializer.serialize("ID_STKTEMP", eff.stackTemplateId);
            serializer.serialize("ID_LOC", eff.locationId);
            break;

        case EventEffectType::CastSpell:
            serializer.serialize("TYPE_SPELL", eff.spellId);
            serializer.serialize("ID_PLAYER1", eff.playerId1);
            break;

        case EventEffectType::CastSpellLoc:
            serializer.serialize("TYPE_SPELL", eff.spellId);
            serializer.serialize("ID_LOC", eff.locationId);
            serializer.serialize("ID_PLAYER1", eff.playerId1);
            break;

        case EventEffectType::ChangeOwner:
            serializer.serialize("ID_STACK", eff.stackId);
            serializer.serialize("ID_PLAYER1", eff.subraceId);
            serializer.serialize("FIRST_ONLY", eff.firstOnly);
            serializer.serialize("PLAY_ANIM", !eff.animation);
            break;

        case EventEffectType::MoveBeside:
            serializer.serialize("ID_STACK", eff.stackId);
            break;

        case EventEffectType::Battle:
            serializer.serialize("ID_STACK", eff.stackId);
            serializer.serialize("FIRST_ONLY", true);
            break;

        case EventEffectType::EnableEvent:
            serializer.serialize("ID_EVENT", eff.eventId);
            serializer.serialize("ENABLE", eff.enable);
            break;

        case EventEffectType::GiveSpell:
            serializer.serialize("TYPE_SPELL", eff.spellId);
            break;

        case EventEffectType::GiveItem:
            serializer.serialize("GIVETO", eff.toCapital ? 1 : 0);
            serializer.serialize("TYPE_ITEM", eff.itemId);
            break;

        case EventEffectType::MoveStack:
            serializer.serialize("ID_STKTEMP", eff.stackId);
            serializer.serialize("ID_LOC", eff.locationId);
            serializer.serialize("BOOLVALUE", eff.moveTrigger);
            break;

        case EventEffectType::Ally:
            serializer.serialize("ID_PLAYER1", eff.playerId1);
            serializer.serialize("ID_PLAYER2", eff.playerId2);
            serializer.serialize("PERMALLI", !eff.permanentAlliance);
            break;

        case EventEffectType::Diplomacy:
            serializer.serialize("ID_PLAYER1", eff.playerId1);
            serializer.serialize("ID_PLAYER2", eff.playerId2);
            serializer.serialize("DIPLOMACY", eff.relation);
            serializer.serialize("ENABLE", !eff.alwaysAtWar);
            break;

        case EventEffectType::Fog: {
            serializer.serialize("ID_LOC", eff.locationId);
            CMidgardID::String idString{};
            objectId.toString(idString);
            serializer.serialize(idString.data(), static_cast<std::uint32_t>(eff.playerIds.size()));
            for (const auto& playerId : eff.playerIds) {
                serializer.serialize("EVENT_ID", objectId);
                serializer.serialize("PLAYER", playerId);
            }
            // In the file ENABLE = 1 means "unfog", 0 means "fog".
            // We invert it here so the template author can write "enable = true" for fog.
            serializer.serialize("ENABLE", !eff.enable);
            serializer.serialize("NUMVALUE", static_cast<std::uint32_t>(eff.fogSize));
            break;
        }

        case EventEffectType::RemoveMountain:
            serializer.serialize("ID_LOC", eff.locationId);
            break;

        case EventEffectType::RemoveLmark:
            serializer.serialize("ID_LMARK", eff.landmarkId);
            // BOOLVALUE is inverted in the file: 0 = play animation, 1 = no animation.
            serializer.serialize("BOOLVALUE", !eff.animation);
            break;

        case EventEffectType::ChangeObjective:
            serializer.serialize("OBJECT_TXT", eff.objective.c_str());
            break;

        case EventEffectType::Popup: {
            serializer.serialize("POPUP_TXT", eff.popupText.c_str());
            serializer.serialize("MUSIC", eff.music.c_str());
            serializer.serialize("SOUND", eff.sound.c_str());
            serializer.serialize("IMAGE", eff.image.c_str());
            serializer.serialize("IMAGE2", eff.image2.c_str());
            serializer.serialize("LEFT_SIDE", eff.leftSide);

            const char* targetStr = "TRI";
            switch (eff.popupTarget) {
            case PopupTarget::Trigger:
                targetStr = "TRI";
                break;
            case PopupTarget::Affected:
                targetStr = "AFF";
                break;
            case PopupTarget::All:
                targetStr = "ALL";
                break;
            }
            serializer.serialize("POPUP_SHOW", targetStr);
            serializer.serialize("BOOLVALUE", eff.portrait);
            break;
        }

        case EventEffectType::ChangeOrder:
            serializer.serialize("ID_STACK", eff.stackId);
            serializer.serialize("ORDER_TARG", eff.targetId);
            serializer.serialize("FIRST_ONLY", eff.firstOnly);
            serializer.serialize("ORDER", static_cast<std::uint32_t>(eff.order));
            break;

        case EventEffectType::DestroyItem:
            serializer.serialize("TYPE_ITEM", eff.itemId);
            serializer.serialize("TRIG_ONLY", eff.triggerOnly);
            break;

        case EventEffectType::RemoveStack:
            serializer.serialize("ID_STACK", eff.stackId);
            serializer.serialize("FIRST_ONLY", eff.firstOnly);
            break;

        case EventEffectType::ChangeLandmark:
            serializer.serialize("ID_LMARK", eff.landmarkId);
            serializer.serialize("TYPE_LMARK", eff.landmarkTypeId);
            break;

        case EventEffectType::ChangeTerrain:
            serializer.serialize("ID_LOC", eff.locationId);
            serializer.serialize("LOOKUP", static_cast<uint32_t>(eff.terrain));
            serializer.serialize("NUMVALUE", eff.radius);
            break;

        case EventEffectType::ModifyVariable:
            serializer.serialize("LOOKUP", static_cast<int32_t>(eff.operation));
            serializer.serialize("NUMVALUE", eff.value);
            serializer.serialize("NUMVALUE2", eff.varIndex);
            break;

        default:
            break;
        }
        ++effectIndex;
    }

    serializer.leaveRecord();
}

} // namespace rsg