#pragma once
#include "eventinfo.h"
#include "scenarioobject.h"
#include <memory>
#include <string>
#include <vector>

namespace rsg {

class Serializer;
class Map;

class MidEvent : public ScenarioObject
{
public:
    MidEvent(const CMidgardID& id);

    const char* rawName() const override
    {
        return ".?AVCMidEvent@@";
    }
    void serialize(Serializer& serializer, const Map& scenario) const override;

    void setName(const std::string& value)
    {
        name = value;
    }
    void setEnabled(bool value)
    {
        enabled = value;
    }
    void setOccurOnce(bool value)
    {
        occurOnce = value;
    }
    void setChance(int value)
    {
        chance = value;
    }
    void setRaces(const std::set<RaceType>& value)
    {
        races = value;
    }
    void setTargetRaces(const std::set<RaceType>& value)
    {
        targetRaces = value;
    }
    void addCondition(const EventConditionInfo& cond)
    {
        conditions.push_back(cond);
    }
    void addEffect(const EventEffectInfo& eff)
    {
        effects.push_back(eff);
    }

private:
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