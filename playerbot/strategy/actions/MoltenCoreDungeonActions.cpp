
#include "playerbot/playerbot.h"
#include "MoltenCoreDungeonActions.h"

using namespace ai;

bool MoveAwayFromRaidAction::Execute(Event& event)
{
    // Living Bomb: get at least ~20 yd away from every other living raid member before it explodes.
    Group* group = bot->GetGroup();
    if (!group)
        return false;

    float cx = 0.0f, cy = 0.0f, nearest = 1000.0f;
    uint32 n = 0;
    for (auto itr = group->GetFirstMember(); itr != nullptr; itr = itr->next())
    {
        Player* member = itr->getSource();
        if (!member || member == bot || !member->IsAlive() || member->GetMapId() != bot->GetMapId() || !bot->IsWithinDist(member, 40.0f))
            continue;
        cx += member->GetPositionX();
        cy += member->GetPositionY();
        nearest = std::min(nearest, bot->GetDistance(member));
        ++n;
    }
    if (!n || nearest >= 20.0f)
        return false;   // already clear of the raid

    cx /= n; cy /= n;
    float dx = bot->GetPositionX() - cx, dy = bot->GetPositionY() - cy;
    float len = sqrt(dx * dx + dy * dy);
    if (len < 0.5f) { dx = cos(bot->GetOrientation()); dy = sin(bot->GetOrientation()); len = 1.0f; }

    // try straight away from the raid first, then turn left/right in steps until a reachable spot is found
    for (float turn : { 0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 1.5f, -1.5f })
    {
        float angle = atan2(dy, dx) + turn;
        float x = cx + cos(angle) * (len + 22.0f), y = cy + sin(angle) * (len + 22.0f), z = bot->GetPositionZ();
        bot->UpdateAllowedPositionZ(x, y, z);
        if (bot->IsWithinLOS(x, y, z + bot->GetCollisionHeight()) && MoveTo(bot->GetMapId(), x, y, z, false, true))
            return true;
    }
    return false;
}
