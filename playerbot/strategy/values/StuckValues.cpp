
#include "playerbot/playerbot.h"
#include "StuckValues.h"

using namespace ai;

uint32 TimeSinceLastChangeValue::Calculate()
{
    UntypedValue* val = context->GetUntypedValue(qualifier);

    if (!val)
        return 0;

    return val->LastChangeDelay();
}

uint32 DistanceMovedSinceValue::Calculate()
{
    uint32 minTimePassed = stoi(getQualifier());

    LogCalculatedValue<WorldPosition>* posVal = dynamic_cast<LogCalculatedValue<WorldPosition>*>(context->GetUntypedValue("current position"));

    bool hasEnoughData = false;
    uint32 maxSqDistance = 0.0;

    for (auto tPos : posVal->ValueLog())
    {
        uint32 timePassed = time(0) - tPos.second;

        if (timePassed > minTimePassed)
            hasEnoughData = true;

        uint32 distance = tPos.first.sqDistance(bot);

        if (distance > maxSqDistance)
            maxSqDistance = distance;
    }

    if (!hasEnoughData)
        return 0;

    return sqrt(maxSqDistance);
}

uint32 CombatHealthAgeValue::Calculate()
{
    std::list<ObjectGuid> attackers = AI_VALUE(std::list<ObjectGuid>, "attackers");

    std::string health = std::to_string(bot->GetHealth());

    uint32 counted = 0;
    for (ObjectGuid const& guid : attackers)
    {
        if (counted >= 10)
            break;

        Unit* attacker = ai->GetUnit(guid);
        if (!attacker || !attacker->IsAlive())
            continue;

        health += "|";
        health += std::to_string(attacker->GetHealth());
        counted++;
    }

    if (!counted)
    {
        lastHealth.clear();
        return 60 * MINUTE;
    }

    time_t now = time(0);
    if (health != lastHealth)
    {
        lastHealth = health;
        lastChange = now;
    }

    return now - lastChange;
}
