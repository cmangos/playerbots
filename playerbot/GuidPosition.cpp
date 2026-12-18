#include "GuidPosition.h"
#include <numeric>
#include <iomanip>
#include <regex>

#include "GameEvents/GameEventMgr.h"
#include "Globals/ObjectAccessor.h"
#include "PlayerbotAI.h"

using namespace ai;
using namespace MaNGOS;

GuidPosition::GuidPosition(std::string qualifier)
{
    std::stringstream b(qualifier);

    uint64 g;
    char p;
    b >> this->mapid >> p >> this->coord_x >> p >> this->coord_y >> p >> this->coord_z >> p >> this->orientation;

    //if (b.tellp() == std::streampos(0))
    //    return;

    b >> p >> g;

    ObjectGuid guid(g);
    ObjectGuid::Set(guid);
}

GuidPosition::GuidPosition(CreationMask type, const std::string& qualifier, const WorldPosition& referencePos, uint32 instanceId)
{
    if (type & CreationMask::COORDINATES)
    {
        static const std::regex pattern(
            R"(^\d+;-?\d+(\.\d+)?;-?\d+(\.\d+)?;-?\d+(\.\d+)?;-?\d+(\.\d+)?$)");
        if (std::regex_match(qualifier, pattern))
        {
            WorldPosition::set(WorldPosition(qualifier));
            GuidPosition::Set(0);
            return;
        }
    }

    if (type & CreationMask::GAMETELE)
    {
        GameTele const* tele = sObjectMgr.GetGameTele(qualifier);
        if (tele)
        {
            set(WorldPosition(tele->mapId, tele->position_x, tele->position_y, tele->position_z, referencePos.orientation));
            GuidPosition::Set(0);
            return;
        }
    }
}

std::string GuidPosition::to_string() const
{
    std::ostringstream b;
    char p = '|';
    b << this->getMapId() << p << this->coord_x << p << this->coord_y << p << this->coord_z << p << this->orientation << p << GetRawValue();
    return b.str();
}

Creature* GuidPosition::GetCreature(uint32 instanceId) const
{
    if (!*this)
        return nullptr;

    if (!getMap(instanceId))
        return nullptr;

    if (Creature* creature = getMap(instanceId)->GetAnyTypeCreature(*this))
        return creature;

    if (GetHigh() == HIGHGUID_UNIT)
        return getMap(instanceId)->GetCreature(GetCounter());

    return nullptr;
}

Unit* GuidPosition::GetUnit(uint32 instanceId) const
{
    if (!*this)
        return nullptr;

    if (IsPlayer())
        return sObjectAccessor.FindPlayer(*this);

    return GetCreature(instanceId);
}

GameObject* GuidPosition::GetGameObject(uint32 instanceId) const
{
    if (!*this)
        return nullptr;

    if (!getMap(instanceId))
        return nullptr;

    Map* map = getMap(instanceId);
    if (GameObject* go = map->GetGameObject(*this))
        return go;

    // Travel stores database spawn GUIDs, while nearby objects expose their
    // runtime GUIDs. The core provides a separate database-spawn lookup.
    if (GameObject* go = map->GetGameObject(GetCounter()))
        if (!GetEntry() || go->GetEntry() == GetEntry())
            return go;

    return nullptr;
}

Player* GuidPosition::GetPlayer() const
{
    if (!*this)
        return nullptr;

    if (IsPlayer())
        return sObjectAccessor.FindPlayer(*this);

    return nullptr;
}

const FactionTemplateEntry* GuidPosition::GetFactionTemplateEntry() const
{
    if (IsPlayer() && GetPlayer())
        return GetPlayer()->GetFactionTemplateEntry();
    if (IsCreature()  && GetCreatureTemplate())
        return sFactionTemplateStore.LookupEntry(GetCreatureTemplate()->Faction);
    if (IsGameObject() && GetGameObjectInfo())
        return sFactionTemplateStore.LookupEntry(GetGameObjectInfo()->faction);

    return nullptr;
}

const ReputationRank GuidPosition::GetReactionTo(const GuidPosition& other, uint32 instanceId) const
{
    const FactionTemplateEntry* thisTemplate = GetFactionTemplateEntry();
    const FactionTemplateEntry* otherTemplate = other.GetFactionTemplateEntry();

    if (!thisTemplate || !otherTemplate)
        return REP_FRIENDLY; // No faction data (e.g. charmed creature without faction): default to friendly, not a crash

    if(other.IsUnit() && other.GetUnit(instanceId))
        if (other.GetUnit(instanceId)->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PLAYER_CONTROLLED))
        {
            if (const Player* unitPlayer = other.GetUnit(instanceId)->GetControllingPlayer())
            {
                if (unitPlayer->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_CONTESTED_PVP) && thisTemplate->IsContestedGuardFaction())
                    return REP_HOSTILE;

                if (const ReputationRank* rank = unitPlayer->GetReputationMgr().GetForcedRankIfAny(thisTemplate))
                    return (*rank);

#ifdef MANGOSBOT_ZERO
                const FactionEntry* unitFactionEntry = sFactionStore.LookupEntry(thisTemplate->faction);

                if (unitFactionEntry)
                    return unitPlayer->GetReputationMgr().IsAtWar(unitFactionEntry) ? REP_HOSTILE : REP_FRIENDLY;
#else
                if (!other.GetUnit(instanceId)->HasFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_IGNORE_REPUTATION))
                {
#ifdef MANGOSBOT_TWO
                    const FactionEntry* thisFactionEntry = sFactionStore.LookupEntry(thisTemplate->faction);
#else
                    const FactionEntry* thisFactionEntry = sFactionStore.LookupEntry<FactionEntry>(thisTemplate->faction);
#endif
                    if (thisFactionEntry && thisFactionEntry->HasReputation())
                    {
                        const ReputationMgr& reputationMgr = unitPlayer->GetReputationMgr();
                        return reputationMgr.GetRank(thisFactionEntry);
                    }
                }
#endif
            }
        }
  
    return PlayerbotAI::GetFactionReaction(thisTemplate, otherTemplate);
}

bool GuidPosition::isDead(uint32 instanceId)
{
    if (!getMap(instanceId))
        return false;

    if (!getMap(instanceId)->IsLoaded(getX(), getY()))
        return false;

    if (IsUnit() && GetUnit(instanceId) && GetUnit(instanceId)->IsInWorld() && GetUnit(instanceId)->IsAlive())
        return false;

    if (IsGameObject() && GetGameObject(instanceId) && GetGameObject(instanceId)->IsInWorld())
        return false;

    return true;
}

uint16 GuidPosition::IsPartOfAPool()
{
    if (IsCreature())
        return sPoolMgr.IsPartOfAPool<Creature>(GetCounter());
    if (IsGameObject())
        return sPoolMgr.IsPartOfAPool<GameObject>(GetCounter());

    return 0;
}

uint16 GuidPosition::GetGameEventId()
{
    if (uint16 pool_id = IsPartOfAPool())
    {
        uint16 top_pool_id = sPoolMgr.IsPartOfTopPool<Pool>(pool_id);

        if (int16 event_id = sGameEventMgr.GetGameEventId<Pool>(top_pool_id))
            return event_id;
    }

    if (IsCreature())
        return sGameEventMgr.GetGameEventId<Creature>(GetCounter());
    if (IsGameObject())
        return sGameEventMgr.GetGameEventId<GameObject>(GetCounter());

    return 0;
}

bool GuidPosition::IsEventUnspawned()
{
    if (int16 event_id = GetGameEventId())
        if (!sGameEventMgr.IsActiveEvent(event_id))
            return true;
    
    return false;
}

std::string GuidPosition::print()
{
    std::ostringstream out;
    out << this->GetRawValue();
    out << ';' << mapid << std::fixed << std::setprecision(2);
    out << ';' << coord_x;
    out << ';' << coord_y;
    out << ';' << coord_z;
    out << ';' << orientation;

    return out.str();
}
