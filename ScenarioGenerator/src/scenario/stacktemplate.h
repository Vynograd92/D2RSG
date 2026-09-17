#pragma once

#include "aipriority.h"
#include "enums.h"
#include "rsgid.h"
#include "scenarioobject.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace rsg {

class MidStackTemplate : public ScenarioObject
{
public:
    struct Unit
    {
        CMidgardID unitId;
        std::uint8_t level{1};
    };

    struct UnitModifier
    {
        std::uint32_t position{0};
        CMidgardID modifierId;
    };

    const char* rawName() const override
    {
        return ".?AVCMidStackTemplate@@";
    }

    explicit MidStackTemplate(const CMidgardID& id);

    void setOwnerId(const CMidgardID& id)
    {
        ownerId = id;
    }
    void setLeaderId(const CMidgardID& id)
    {
        leaderId = id;
    }
    void setLeaderLevel(std::uint8_t value)
    {
        leaderLevel = value;
    }
    void setName(const std::string& value)
    {
        name = value;
    }
    void setOrderTargetId(const CMidgardID& id)
    {
        orderTargetId = id;
    }
    void setSubraceId(const CMidgardID& id)
    {
        subraceId = id;
    }
    void setOrder(OrderType value)
    {
        order = value;
    }
    void setUseFacing(bool value)
    {
        useFacing = value;
    }
    void setFacing(std::uint8_t value)
    {
        facing = value;
    }
    void setAiPriority(const AiPriority& value)
    {
        aiPriority = value;
    }

    void addUnit(const Unit& unit)
    {
        units.push_back(unit);
    }

    void setSlot(std::size_t slot, std::int32_t unitIndex)
    {
        if (slot < positions.size()) {
            positions[slot] = unitIndex;
        }
    }

    void addModifier(const UnitModifier& mod)
    {
        modifiers.push_back(mod);
    }

    void serialize(Serializer& serializer, const Map& scenario) const override;

private:
    CMidgardID ownerId;
    CMidgardID leaderId;
    std::uint8_t leaderLevel{1};
    std::string name;
    CMidgardID orderTargetId;
    CMidgardID subraceId;
    OrderType order{OrderType::Stand};

    std::vector<Unit> units;
    std::array<std::int32_t, 6> positions{{-1, -1, -1, -1, -1, -1}};

    bool useFacing{false};
    std::uint8_t facing{0};

    std::vector<UnitModifier> modifiers;

    AiPriority aiPriority;
};

} // namespace rsg