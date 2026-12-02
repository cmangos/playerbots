#pragma once
#include "playerbot/strategy/Multiplier.h"
#include "playerbot/strategy/Strategy.h"

namespace ai
{
    class ConserveManaMultiplier : public Multiplier
    {
    public:
        ConserveManaMultiplier(PlayerbotAI* ai) : Multiplier(ai, "conserve mana") {}

    public:
        virtual float GetValue(Action* action) override;
    };

    class HealerAutoSaveManaMultiplier : public Multiplier
    {
    public:
        HealerAutoSaveManaMultiplier(PlayerbotAI* ai) : Multiplier(ai, "healer save mana") {}

    public:
        virtual float GetValue(Action* action) override;
    };

    class ConserveManaStrategy : public Strategy
    {
    public:
        ConserveManaStrategy(PlayerbotAI* ai) : Strategy(ai) {}
        std::string getName() override { return "conserve mana"; }

#ifdef GenerateBotHelp
        virtual std::string GetHelpName() { return "conserve mana"; } //Must equal iternal name
        virtual std::string GetHelpDescription() {
            return "This strategy makes healer bots skip heals that waste mana once their mana is below\n"
                   "AiPlayerbot.SaveManaThreshold.";
        }
        virtual std::vector<std::string> GetRelatedStrategies() { return { }; }
#endif
    private:
        void InitCombatMultipliers(std::list<Multiplier*> &multipliers) override;
    };
}
