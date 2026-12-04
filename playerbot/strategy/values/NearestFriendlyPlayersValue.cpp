
#include "playerbot/playerbot.h"
#include "NearestFriendlyPlayersValue.h"
#include "PossibleTargetsValue.h"

#include "Grids/GridNotifiers.h"
#include "Grids/GridNotifiersImpl.h"
#include "Grids/CellImpl.h"

using namespace ai;
using namespace MaNGOS;

void NearestFriendlyPlayersValue::FindUnits(std::list<Unit*> &targets)
{
    AnyFriendlyUnitInObjectRangeCheck u_check(bot, range);
    UnitListSearcher<AnyFriendlyUnitInObjectRangeCheck> searcher(targets, u_check);
    Cell::VisitAllObjects(bot, searcher, range);
}

bool NearestFriendlyPlayersValue::AcceptUnit(Unit* unit)
{
    ObjectGuid guid = unit->GetObjectGuid();
    if (!guid.IsPlayer() || guid == ai->GetBot()->GetObjectGuid())
        return false;

    // Stealthed or invisible players are left out until the bot detects them, as a player's client does
    return !PossibleTargetsValue::IsHiddenFrom(unit, bot);
}
