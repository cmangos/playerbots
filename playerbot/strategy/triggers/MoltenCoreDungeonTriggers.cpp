
#include "playerbot/playerbot.h"
#include "MoltenCoreDungeonTriggers.h"
#include "Grids/GridNotifiers.h"
#include "Grids/GridNotifiersImpl.h"
#include "Grids/CellImpl.h"

using namespace ai;

Creature* ai::FindAliveCreature(Player* bot, uint32 entry, float range)
{
    std::list<Unit*> creatures;
    MaNGOS::AllCreaturesOfEntryInRangeCheck check(bot, entry, range);
    MaNGOS::UnitListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(creatures, check);
    Cell::VisitAllObjects(bot, searcher, range);
    for (Unit* unit : creatures)
        if (unit->IsAlive())
            return (Creature*)unit;
    return nullptr;
}

bool GeddonInfernoTrigger::IsActive()
{
    Creature* boss = FindAliveCreature(bot, 12056, 60.0f);    // Baron Geddon
    return boss && boss->HasAura(19695) && bot->GetDistance2d(boss->GetPositionX(), boss->GetPositionY()) < 20.0f;   // Inferno
}

bool GeddonLivingBombTrigger::IsActive()
{
    return bot->HasAura(20475);   // Living Bomb (also after Geddon died)
}
