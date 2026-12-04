#include "playerbot/playerbot.h"
#include "NearestUnitsValue.h"
#include "PossibleTargetsValue.h"

using namespace ai;

bool NearestStealthedUnitsValue::AcceptUnit(Unit* unit)
{
    if (!unit || !unit->IsAlive() || !sServerFacade.IsHostileTo(unit, bot))
        return false;

    if (!unit->HasAuraType(SPELL_AURA_MOD_STEALTH) && !unit->HasAuraType(SPELL_AURA_MOD_INVISIBILITY))
        return false;

    // Only units the bot detects: a player can only aim at a unit their client shows
    return !PossibleTargetsValue::IsHiddenFrom(unit, bot);

    /*uint32 dispelMask = 0;
    dispelMask |= GetDispellMask(DispelType(DISPEL_STEALTH));
    dispelMask |= GetDispellMask(DispelType(DISPEL_INVISIBILITY));

    return unit->HasMechanicMaskOrDispelMaskAura(dispelMask, 0, bot);*/
}
