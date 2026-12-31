
#include "playerbot/playerbot.h"
#include "InvalidTargetValue.h"
#include "PossibleAttackTargetsValue.h"
#include "PossibleTargetsValue.h"
#include "EnemyPlayerValue.h"
#include "playerbot/PlayerbotAIConfig.h"
#include "playerbot/ServerFacade.h"

using namespace ai;

bool InvalidTargetValue::Calculate()
{
    Unit* target = ai->GetUnit(AI_VALUE(ObjectGuid, qualifier));
    if (!target || !target->IsInWorld() || target->GetMapId() != bot->GetMapId())
    {
        return true;
    }

    Unit* duelTarget = ai->GetUnit(AI_VALUE(ObjectGuid, "duel target"));
    if (duelTarget && duelTarget == target)
    {
        return false;
    }

    if (qualifier == "current target")
    {
        if (target->GetObjectGuid() != bot->GetSelectionGuid())
        {
            return true;
        }

        // Lose the selection when the target vanishes in stealth/invisibility
        if (PossibleTargetsValue::IsHiddenFrom(target, bot))
        {
            return true;
        }
    }

    const bool validTarget = PossibleAttackTargetsValue::IsValid(target, bot);
    if (!validTarget)
    {
        std::list<ObjectGuid> attackers = AI_VALUE(std::list<ObjectGuid>, "possible attack targets");
        if (std::find(attackers.begin(), attackers.end(), target->GetObjectGuid()) != attackers.end())
        {
            return false;
        }

        // A totem has no victim, threat list or target, so it never counts as valid above. Tanks stay on the mobs.
        if (qualifier == "current target" && target->IsCreature() && target->IsAlive() && static_cast<Creature*>(target)->IsTotem() && !ai->IsTank(bot))
        {
            const Unit* owner = target->GetOwner();
            attackers = AI_VALUE(std::list<ObjectGuid>, "attackers");
            if (owner && owner->IsCreature() && std::find(attackers.begin(), attackers.end(), target->GetObjectGuid()) != attackers.end())
                return !PossibleAttackTargetsValue::IsPossibleTarget(target, bot, sPlayerbotAIConfig.sightDistance, false);
        }
    }

    return !validTarget;
}