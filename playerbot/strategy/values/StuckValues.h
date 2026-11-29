#pragma once
#include "playerbot/strategy/Value.h"


namespace ai
{
    class TimeSinceLastChangeValue : public Uint32CalculatedValue, public Qualified
    {
    public:
        TimeSinceLastChangeValue(PlayerbotAI* ai, std::string name = "time since last change") : Uint32CalculatedValue(ai, name), Qualified() {}
        
        virtual uint32 Calculate() override;
    };

    class DistanceMovedSinceValue : public Uint32CalculatedValue, public Qualified
    {
    public:
        DistanceMovedSinceValue(PlayerbotAI* ai, std::string name = "distance moved since") : Uint32CalculatedValue(ai, name) {}
        virtual uint32 Calculate() override;
    };

    class CombatHealthAgeValue : public Uint32CalculatedValue
    {
    public:
        CombatHealthAgeValue(PlayerbotAI* ai, std::string name = "combat health age") : Uint32CalculatedValue(ai, name, 2) {}
        virtual uint32 Calculate() override;

    private:
        std::string lastHealth;
        time_t lastChange = time(0);
    };
}
