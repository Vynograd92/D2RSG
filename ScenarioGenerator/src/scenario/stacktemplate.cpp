#include "stacktemplate.h"
#include "serializer.h"
#include <cstdio>

namespace rsg {

MidStackTemplate::MidStackTemplate(const CMidgardID& id)
    : ScenarioObject(id)
{ }

void MidStackTemplate::serialize(Serializer& serializer, const Map& scenario) const
{
    serializer.enterRecord();

    serializer.serialize("ID", objectId);
    serializer.serialize("OWNER", ownerId);
    serializer.serialize("LEADER", leaderId);
    serializer.serialize("LEADER_LVL", static_cast<std::uint32_t>(leaderLevel));
    serializer.serialize("NAME_TXT", name.c_str());
    serializer.serialize("ORDER_TARG", orderTargetId);
    serializer.serialize("SUBRACE", subraceId);
    serializer.serialize("ORDER", static_cast<std::uint32_t>(order));

    for (int i = 0; i < 6; ++i) {
        char unitName[16];
        char levelName[16];
        std::snprintf(unitName, sizeof(unitName), "UNIT_%d", i);
        std::snprintf(levelName, sizeof(levelName), "UNIT_%d_LVL", i);

        if (i < static_cast<int>(units.size())) {
            serializer.serialize(unitName, units[i].unitId);
            serializer.serialize(levelName, static_cast<std::uint32_t>(units[i].level));
        } else {
            serializer.serialize(unitName, emptyId);
            serializer.serialize(levelName, static_cast<std::uint32_t>(0));
        }
    }

    for (int i = 0; i < 6; ++i) {
        char posName[16];
        std::snprintf(posName, sizeof(posName), "POS_%d", i);
        serializer.serialize(posName, positions[i]);
    }

    serializer.serialize("USE_FACING", useFacing);
    serializer.serialize("FACING", static_cast<std::uint32_t>(facing));

    CMidgardID::String idString{};
    objectId.toString(idString);
    serializer.serialize(idString.data(), static_cast<std::uint32_t>(modifiers.size()));

    for (const auto& mod : modifiers) {
        serializer.serialize("UNIT_POS", static_cast<std::uint32_t>(mod.position));
        serializer.serialize("MODIF_ID", mod.modifierId);
    }

    serializer.serialize("AIPRIORITY", static_cast<std::uint32_t>(aiPriority.getPriority()));

    serializer.leaveRecord();
}

} // namespace rsg