#include "playerbot/playerbot.h"
#include "CommandSetup.h"
#include "playerbot/WorldPosition.h"
#include "playerbot/TravelMgr.h"
#include "Grids/GridNotifiers.h"
#include "Grids/GridNotifiersImpl.h"
#include "Grids/CellImpl.h"
#include "TestAction.h"
#include "TestRegistry.h"
#include "playerbot/ServerFacade.h"
#include "playerbot/LootObjectStack.h"
#include "playerbot/RandomPlayerbotMgr.h"
#include "playerbot/strategy/values/PossibleTargetsValue.h"
#include "playerbot/strategy/actions/MovementActions.h"
#include "Entities/Transports.h"

using namespace ai;

namespace
{
    bool ApplyTestAura(Unit* target, uint32 spellId, uint8& visibilityGroup)
    {
        visibilityGroup = VISIBILITY_ON;
        if (!target)
            return false;

        SpellEntry const* spellInfo = sSpellTemplate.LookupEntry<SpellEntry>(spellId);
        if (!spellInfo)
            return false;

        SpellAuraHolder* holder = CreateSpellAuraHolder(spellInfo, target, target);
        if (!holder)
            return false;

        uint32 applied = 0;
        for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            uint8 const eff = spellInfo->Effect[i];
            if (eff != SPELL_EFFECT_APPLY_AURA && eff != SPELL_EFFECT_PERSISTENT_AREA_AURA)
                continue;

            int32 basePoints = spellInfo->CalculateSimpleValue(SpellEffectIndex(i));
            int32 damage = 0;
            Aura* aura = CreateAura(spellInfo, SpellEffectIndex(i), &damage, &basePoints, holder, target);
            holder->AddAura(aura, SpellEffectIndex(i));
            ++applied;
        }

        if (!applied)
        {
            delete holder;
            return false;
        }

        if (!target->AddSpellAuraHolder(holder))
        {
            delete holder;
            return false;
        }

        visibilityGroup = uint8(target->GetVisibility());
        return true;
    }
}

TestResult CommandSetupTeleport::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    GuidPosition loc;
    if (!TestRegistry::ParseLocation(params, loc))
    {
        message = "Invalid teleport location: " + params;
        return TestResult::IMPOSSIBLE;
    }

    if (PlayerbotAI::TeleportSafe(bot, loc.mapid, loc.coord_x, loc.coord_y, loc.coord_z, bot->GetOrientation()))
    {
        return TestResult::PASS;
    }
    else
    {
        message = "Teleport failed to " + params;
        return TestResult::IMPOSSIBLE;
    }
}

TestResult CommandSetupGM::Execute(const std::string& params, Player* bot, PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    if (params == "on")
    {
        bot->SetGameMaster(true);
        bot->GetSession()->SendNotification(LANG_GM_ON);
        return TestResult::PASS;
    }
    else if (params == "off")
    {
        bot->SetGameMaster(false);
        bot->GetSession()->SendNotification(LANG_GM_OFF);
        return TestResult::PASS;
    }
    else if (params == "visible on")
    {
        bot->SetGMVisible(true);
        bot->GetSession()->SendNotification(LANG_INVISIBLE_VISIBLE);
        return TestResult::PASS;
    }
    else if (params == "visible off")
    {
        bot->SetGMVisible(false);
        bot->GetSession()->SendNotification(LANG_INVISIBLE_INVISIBLE);
        return TestResult::PASS;
    }
    else if (params == "fly on")
    {
        bot->SetCanFly(true);
        bot->GetSession()->SendNotification(LANG_COMMAND_FLYMODE_STATUS);
        return TestResult::PASS;
    }
    else if (params == "fly off")
    {
        bot->SetCanFly(false);
        bot->GetSession()->SendNotification(LANG_COMMAND_FLYMODE_STATUS);
        return TestResult::PASS;
    }
    else
    {
        message = "Invalid parameter for setgm: " + params + ". Use 'on' or 'off'.";
        return TestResult::IMPOSSIBLE;
    }
}

TestResult CommandSetupGiveItem::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    std::string param = params;

    bool isBank = false;
    if (param.find("bank ") == 0)
    {
        isBank = true;
        param = param.substr(5); // Remove "bank " prefix
    }  
    
    uint32 itemId = atoi(param.c_str());
    if (itemId > 0)
    {

        Item* pItem = bot->StoreNewItemInInventorySlot(itemId, 1);

        if (!pItem)
        {
            message = "Failed to create item with ID: " + param;
            return TestResult::IMPOSSIBLE;
        }

        bot->SendNewItem(pItem, 1, true, false, false);

        if (isBank)
        {
            ItemPosCountVec dest;
            uint8 bagSlot;
            InventoryResult msg = bot->CanBankItem(NULL_BAG, NULL_SLOT, dest, pItem, false, bagSlot);

            if (msg != EQUIP_ERR_OK)
            {
                message = "Item can not be stored in bank: " + params;
                return TestResult::IMPOSSIBLE;
            }

            bot->RemoveItem(pItem->GetBagSlot(), pItem->GetSlot(), true);
            bot->BankItem(dest, pItem, true);
        }

        return TestResult::PASS;
    }
    else
    {
        message = "Invalid item ID: " + params;
        return TestResult::IMPOSSIBLE;
    }
}

TestResult CommandSetupEquipItem::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    uint32 itemId = atoi(params.c_str());
    if (itemId > 0)
    {
        bot->StoreNewItemInInventorySlot(itemId, 1);
        return TestResult::PASS;
    }
    else
    {
        message = "Invalid item ID: " + params;
        return TestResult::IMPOSSIBLE;
    }
}

TestResult CommandSetupClearMobs::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    float radius = 50.0f;
    size_t pos = params.find("radius");
    if (pos != std::string::npos)
    {
        std::string radStr = params.substr(pos + 6);
        if (!radStr.empty() && radStr[0] == '=')
            radStr = radStr.substr(1);
        radius = atof(radStr.c_str());
    }

    uint32 exceptEntry = 0;
    size_t exceptPos = params.find("except=");
    if (exceptPos != std::string::npos)
    {
        std::string exceptStr = params.substr(exceptPos + 7);
        size_t spacePos = exceptStr.find(' ');
        if (spacePos != std::string::npos)
            exceptStr = exceptStr.substr(0, spacePos);
        exceptEntry = atoi(exceptStr.c_str());
    }

    // Force load the grid at bot's location to ensure creatures are visible
    bot->GetMap()->ForceLoadGrid(bot->GetPositionX(), bot->GetPositionY());

    std::list<Creature*> creatures;
    MaNGOS::AnyUnitInObjectRangeCheck checker(bot, radius);
    MaNGOS::CreatureListSearcher<MaNGOS::AnyUnitInObjectRangeCheck> searcher(creatures, checker);
    Cell::VisitAllObjects(bot, searcher, radius);

    uint32 cleared = 0;
    for (auto& creature : creatures)
    {
        if (!creature->IsAlive())
            continue;

        if (exceptEntry && creature->GetEntry() == exceptEntry)
        {
            sLog.outString("[TestAction] clear: SKIPPING boss %s (entry %u)", creature->GetName(), creature->GetEntry());
            continue;
        }

        // Skip critters and non-combat pets
#ifndef MANGOSBOT_ZERO 
        if (creature->GetCreatureType() == CREATURE_TYPE_CRITTER || creature->GetCreatureType() == CREATURE_TYPE_NON_COMBAT_PET)
#else          
        if (creature->GetCreatureType() == CREATURE_TYPE_CRITTER)
#endif
            continue;

        creature->SetDeathState(JUST_DIED);
        creature->SetHealth(0);
        cleared++;
    }
    sLog.outString("[TestAction] clear: killed %u creatures, except entry %u", cleared, exceptEntry);
    return TestResult::PASS;
}

TestResult CommandSetupSetDestination::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    std::string dest = params;
    bool nonForced = false;
    if (params.find("destination ") == 0)
        dest = params.substr(std::string("destination ").length());

    // Optional trailing qualifier: "... nonforced" lets the bot genuinely travel to the
    // destination instead of pinning it (a forced target fights the arrival check that
    // teleported-delivery bypasses).
    const std::string nonForcedTag = " nonforced";
    if (dest.size() > nonForcedTag.size() &&
        dest.compare(dest.size() - nonForcedTag.size(), nonForcedTag.size(), nonForcedTag) == 0)
    {
        nonForced = true;
        dest.erase(dest.size() - nonForcedTag.size());
    }

    GuidPosition loc;
    if (!TestRegistry::ParseLocation(dest, loc))
    {
        message = "Invalid destination: " + dest;
        return TestResult::IMPOSSIBLE;
    }

    ctx.destinationPosition = loc;

    AiObjectContext* context = ai->GetAiObjectContext();
    TravelTarget* target = AI_VALUE(TravelTarget*,"travel target");
    if (target)
    {
        // Pass the guid-backed entry through: rpg triggers match "rpg target entry == travel
        // target entry" for gray/low-level quests, and a coords-only destination reports 0.
        std::shared_ptr<TemporaryTravelDestination> tempDest = TemporaryTravelDestination::Create(loc, (int32)loc.GetEntry());
        target->SetTarget(tempDest);
        target->SetStatus(TravelStatus::TRAVEL_STATUS_TRAVEL);
        target->SetForced(!nonForced);
        target->SetConditions({"not::manual bool::is travel refresh"});

        // The default TRAVEL budget is distance-based (2x theoretical walk time + 3 s), sized for
        // destinations the bot itself picks from far away. A test's 90 yd drop computes to ~16 s,
        // so any real-world delay on the leg (one combat, a mount-up, the 10 s re-path gate)
        // expires the target before the arrival flip can happen and the default re-roll machinery
        // steals the destination (BL-47(a)). Grant a real leg budget instead; the arrival flip to
        // WORK then uses the destination's fixed 5-minute expire, as designed.
        if (nonForced)
            target->SetExpireIn(20 * MINUTE * IN_MILLISECONDS); // reviewer P3: stay above the test monitor's 900 s fail line so a late arrival still finds a live target

        if (!nonForced && !ai->HasStrategy("travel", BotState::BOT_STATE_NON_COMBAT))
            ai->ChangeStrategy("+travel once", BotState::BOT_STATE_NON_COMBAT);
    }
    else
    {
        message = "Could not get travel target value";
        return TestResult::IMPOSSIBLE;
    }
    return TestResult::PASS;
}

TestResult CommandSetupTravelCopy::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    if (ctx.spawnedBots.empty())
    {
        message = "copy travel target needs a spawned bot";
        return TestResult::IMPOSSIBLE;
    }

    Player* spawned = sObjectMgr.GetPlayer(ctx.spawnedBots.front());
    if (!spawned || !spawned->IsInWorld() || !spawned->GetPlayerbotAI())
        return TestResult::PENDING;

    AiObjectContext* context = ai->GetAiObjectContext();
    TravelTarget* hostTarget = AI_VALUE(TravelTarget*, "travel target");
    if (!hostTarget || !hostTarget->GetDestination())
    {
        message = "The host has no travel destination to copy";
        return TestResult::IMPOSSIBLE;
    }

    TravelTarget* copyTarget = spawned->GetPlayerbotAI()->GetAiObjectContext()->GetValue<TravelTarget*>("travel target")->Get();
    if (!copyTarget)
    {
        message = "The spawned bot has no travel target";
        return TestResult::IMPOSSIBLE;
    }

    copyTarget->CopyTarget(hostTarget);
    copyTarget->SetForced(true);

    ctx.travelCopyTitle = copyTarget->GetDestination()->GetTitle();
    message = "Copied travel destination " + ctx.travelCopyTitle;

    return TestResult::PASS;
}

// BL-46: aim the bot's rpg machinery at a specific world object. After this step the normal
// chain runs: arrival flips the travel target to WORK, the rpg trigger fires, and the
// accept/hand-in action runs - the bot decides, the step only points it.
TestResult CommandSetupRpgTarget::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    std::string target = params;
    if (target.find("rpg target ") == 0)
        target = target.substr(std::string("rpg target ").length());

    GuidPosition loc;
    if (!TestRegistry::ParseLocation(target, loc))
    {
        message = "Invalid rpg target: " + target;
        return TestResult::IMPOSSIBLE;
    }

    AiObjectContext* context = ai->GetAiObjectContext();
    SET_AI_VALUE(GuidPosition, "rpg target", loc);
    return TestResult::PASS;
}

TestResult CommandSetupTeleportGroup::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    Group* group = bot->GetGroup();
    if (!group)
    {
        // BL-44: a missing group used to be a silent PASS ("skipping"), which let a lost group join
        // (BL-42) surface later as the hop monitor's timeout. Fail honestly at the moment of the hop.
        message = "teleport group: group never formed (bot has no group)";
        return TestResult::ABORT;
    }

    // BL-44: optional "expect=<n>" - abort when the group never reached the expected size instead of
    // delivering to a fragment and letting the pass monitor time out.
    uint32 expect = 0;
    {
        std::string expectKey = "expect=";
        size_t pos = params.find(expectKey);
        if (pos != std::string::npos)
        {
            std::string valueStr = params.substr(pos + expectKey.length());
            size_t end = valueStr.find(' ');
            if (end != std::string::npos)
                valueStr = valueStr.substr(0, end);
            if (!valueStr.empty() && std::all_of(valueStr.begin(), valueStr.end(), ::isdigit))
                expect = (uint32)atoi(valueStr.c_str());
        }
    }
    if (expect && group->GetMembersCount() < expect)
    {
        message = "teleport group: group never formed (size " + std::to_string(group->GetMembersCount()) +
                  " < expected " + std::to_string(expect) + ")";
        return TestResult::ABORT;
    }

    float x = bot->GetPositionX();
    float y = bot->GetPositionY();
    float z = bot->GetPositionZ();
    uint32 mapId = bot->GetMapId();
    float orient = bot->GetOrientation();

    uint32 count = 0;
    std::string states;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->getSource();
        if (!member || member == bot)
            continue;

        // Test bots normally share the host's map, but route through the owning thread anyway so
        // the helper stays safe (and consistent with the rest of the codebase) if a test spans maps.
        //
        // The delivery is logged from *inside* the callback, because that is the only place that knows it
        // happened: RunOnOwningThread runs the callback inline when the member is on this map and defers
        // it to the world thread otherwise, and it silently skips a member that is out of world or
        // mid-teleport. The previous version counted the call instead, so "Teleported 3 group members"
        // could mean three no-ops. Logging inside the callback is also race-free: it runs on whichever
        // thread actually performs the move.
        states += " " + std::string(member->GetName()) + "(map" + std::to_string(member->GetMapId()) +
                  ",inWorld=" + (member->IsInWorld() ? "1" : "0") +
                  ",tp=" + (member->IsBeingTeleported() ? "1" : "0") + ")";

        ai->RunOnOwningThread(member, [&ctx, mapId, x, y, z, orient](Player* m)
        {
            // The return value matters: Player::TeleportTo refuses a charmed player, an invalid
            // coordinate, or a map the player may not enter - reporting the attempt without it was the
            // original over-claim. outDetail because one line per member per call is too much noise for
            // the generated instance scenarios; run with LogLevel = 2 to see it.
            const uint32 fromMap = m->GetMapId();
            const bool wasInWorld = m->IsInWorld();
            const bool wasTeleporting = m->IsBeingTeleported();
            const bool moved = PlayerbotAI::TeleportSafe(m, mapId, x, y, z, orient);

            // BL-44: record the members that were ACTUALLY delivered (moved=true). The "group on map"
            // monitor switches to causal mode when this sink is non-empty, so a member that roams to
            // the host's map by coincidence can no longer satisfy the pass condition. ctx (TestAction's
            // member) outlives the deferred callback: callbacks run on the next world tick while the
            // test is still in its observe window.
            if (moved)
                ctx.RecordDeliveredGroupMember(m->GetObjectGuid());

            sLog.outDetail("[TestAction] teleport group: delivering %s to map %u (from map %u, inWorld=%d, tp=%d) -> moved=%d",
                m->GetName(), mapId, fromMap, wasInWorld ? 1 : 0, wasTeleporting ? 1 : 0, moved ? 1 : 0);
        });
        ++count;
    }

    sLog.outString("[TestAction] teleport group: issued %u to map %u at (%.1f, %.1f, %.1f);%s",
        count, mapId, x, y, z, states.c_str());
    return TestResult::PASS;
}

TestResult CommandSetupPull::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    bool const useFocus = params.find("focus") == 0;
    uint32 entryId = useFocus ? ctx.focusMobEntry : (uint32)atoi(params.c_str());
    if (!entryId)
    {
        message = "Invalid creature entry: " + params;
        return TestResult::IMPOSSIBLE;
    }

    // Force load the grid at bot's location to ensure creatures are visible
    bot->GetMap()->ForceLoadGrid(bot->GetPositionX(), bot->GetPositionY());

    Creature* target = nullptr;
    if (useFocus)
    {
        Creature* focus = bot->IsInWorld() && bot->GetMap() ? bot->GetMap()->GetCreature(ctx.focusMobGuid) : nullptr;
        if (focus && focus->IsInWorld() && focus->IsAlive())
            target = focus;
        else
            sLog.outString("[TestAction] Bot %s pull focus: focus creature %u is gone, falling back to an entry search for %u",
                bot->GetName(), ctx.focusMobGuid.GetCounter(), entryId);
    }

    // First: search via Cell::VisitWorldObjects
    if (!target)
    {
        std::list<Creature*> creatures;
        MaNGOS::AnyUnitInObjectRangeCheck checker(bot, 500.0f);
        MaNGOS::CreatureListSearcher<MaNGOS::AnyUnitInObjectRangeCheck> searcher(creatures, checker);
        Cell::VisitWorldObjects(bot, searcher, 500.0f);

        for (auto& creature : creatures)
        {
            if (creature->GetEntry() == entryId && creature->IsAlive())
            {
                target = creature;
                break;
            }
        }
    }

    // Second: search via Map object store (finds creatures not in loaded grid cells)
    if (!target)
    {
        auto& store = bot->GetMap()->GetObjectsStore();
        for (auto itr = store.begin<Creature>(); itr != store.end<Creature>(); ++itr)
        {
            if (Creature* c = itr->second)
            {
                if (c->GetEntry() == entryId && c->IsAlive())
                {
                    target = c;
                    sLog.outString("[TestAction] pull: found %s (entry %u) via map store at dist %.1f",
                        c->GetName(), entryId, bot->GetDistance(c));
                    break;
                }
            }
        }
    }

    // Third: spawn the creature if it doesn't exist in the instance
    if (!target)
    {
        static bool pullDebugLogged = false;
        if (!pullDebugLogged)
        {
            sLog.outString("[TestAction] pull %u: creature not found on map %u at (%.1f, %.1f, %.1f), spawning it",
                entryId, bot->GetMapId(),
                bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
            pullDebugLogged = true;
        }

        target = bot->SummonCreature(entryId,
            bot->GetPositionX() + 5.0f, bot->GetPositionY(), bot->GetPositionZ(),
            bot->GetOrientation() + M_PI_F,
            TEMPSPAWN_MANUAL_DESPAWN, 0);

        if (!target)
        {
            message = "Failed to spawn creature entry " + std::to_string(entryId);
            return TestResult::IMPOSSIBLE;
        }

        sLog.outString("[TestAction] pull: spawned %s (entry %u) near bot", target->GetName(), entryId);
    }

    if (bot->IsMounted())
        bot->Unmount();

    bot->SetSelectionGuid(target->GetObjectGuid());
    bot->Attack(target, true);
    // Make the boss attack the bot too (prevents evade)
    if (target->AI())
        target->AI()->AttackStart(bot);
    // Disable leashing so the boss doesn't evade
    target->GetCombatManager().SetLeashingDisable(true);
    ctx.focusMobEntry = entryId;
    ctx.focusMobGuid = target->GetObjectGuid();

    uint32 stealthSpell = 0;
    size_t stealthPos = params.find("stealth=");
    if (stealthPos != std::string::npos)
        stealthSpell = (uint32)atoi(params.c_str() + stealthPos + 8);

    if (stealthSpell)
    {
        uint8 visibilityGroup = VISIBILITY_ON;
        if (!ApplyTestAura(target, stealthSpell, visibilityGroup))
        {
            message = "pull: failed to apply stealth spell " + std::to_string(stealthSpell);
            return TestResult::IMPOSSIBLE;
        }

        WorldObject* viewPoint = bot->GetCamera().GetBody();
        bool const visible = viewPoint && target->IsVisibleForOrDetect(bot, viewPoint, true);

        sLog.outString("[TestAction] Bot %s pulled creature %s (entry %u) with stealth spell %u, visibility group %u, attackers %u, bot sees it: %s",
            bot->GetName(), target->GetName(), entryId, stealthSpell, uint32(visibilityGroup),
            uint32(target->getAttackers().size()), visible ? "yes" : "no");

        if (params.find("require visible") != std::string::npos && !visible)
        {
            message = "pull: the engine hides a unit that is attacking the bot (visibility group " +
                std::to_string(uint32(visibilityGroup)) + ", attackers " + std::to_string(uint32(target->getAttackers().size())) + ")";
            return TestResult::IMPOSSIBLE;
        }

        return TestResult::PASS;
    }

    sLog.outString("[TestAction] Bot %s pulling creature %s (entry %u) at distance %.1f",
        bot->GetName(), target->GetName(), entryId, bot->GetDistance(target));
    return TestResult::PASS;
}

TestResult CommandSpawnMob::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    uint32 entryId = atoi(params.c_str());
    if (!entryId)
    {
        message = "Invalid creature entry: " + params;
        return TestResult::IMPOSSIBLE;
    }

    float distance = 5.0f;
    size_t distancePos = params.find("dist=");
    if (distancePos != std::string::npos)
        distance = atof(params.c_str() + distancePos + 5);

    if (distance <= 0.0f)
    {
        message = "Invalid spawn distance: " + params;
        return TestResult::IMPOSSIBLE;
    }

    uint32 spawnLevel = 0;
    size_t levelPos = params.find("level=");
    if (levelPos != std::string::npos)
        spawnLevel = (uint32)atoi(params.c_str() + levelPos + 6);

    float leashRange = 0.0f;
    size_t leashPos = params.find("leash=");
    if (leashPos != std::string::npos)
        leashRange = atof(params.c_str() + leashPos + 6);

    if (leashPos != std::string::npos && leashRange <= 0.0f)
    {
        message = "Invalid leash range: " + params;
        return TestResult::IMPOSSIBLE;
    }

    uint32 stealthSpell = 0;
    size_t stealthPos = params.find("stealth=");
    if (stealthPos != std::string::npos)
        stealthSpell = (uint32)atoi(params.c_str() + stealthPos + 8);

    if (stealthPos != std::string::npos && !stealthSpell)
    {
        message = "Invalid stealth spell: " + params;
        return TestResult::IMPOSSIBLE;
    }

    float x = bot->GetPositionX() + distance;
    float y = bot->GetPositionY();

    size_t towardPos = params.find("toward ");
    if (towardPos != std::string::npos)
    {
        std::string towardName = params.substr(towardPos + 7);
        size_t nameEnd = towardName.find(' ');
        if (nameEnd != std::string::npos)
            towardName = towardName.substr(0, nameEnd);

        GuidPosition toward;
        if (!TestRegistry::ParseLocation(towardName, toward))
        {
            message = "Invalid spawn direction: " + towardName;
            return TestResult::IMPOSSIBLE;
        }

        float dx = toward.coord_x - bot->GetPositionX();
        float dy = toward.coord_y - bot->GetPositionY();
        float length = sqrt(dx * dx + dy * dy);
        if (length > 1.0f)
        {
            x = bot->GetPositionX() + dx / length * distance;
            y = bot->GetPositionY() + dy / length * distance;
        }
    }

    bot->GetMap()->ForceLoadGrid(bot->GetPositionX(), bot->GetPositionY());

    TempSpawnSettings settings(bot, entryId, x, y, bot->GetPositionZ(),
        bot->GetOrientation() + M_PI_F, TEMPSPAWN_MANUAL_DESPAWN, 0);
    settings.level = spawnLevel;

#ifdef MANGOSBOT_TWO
    Creature* spawned = WorldObject::SummonCreature(settings, bot->GetMap(), bot->GetPhaseMask());
#else
    Creature* spawned = WorldObject::SummonCreature(settings, bot->GetMap());
#endif

    if (!spawned)
    {
        message = "Failed to spawn creature entry " + std::to_string(entryId);
        return TestResult::IMPOSSIBLE;
    }

    ctx.focusMobEntry = entryId;
    ctx.focusMobGuid = spawned->GetObjectGuid();
    ctx.focusMobPassive = true;

    if (leashRange > 0.0f)
    {
        float const sx = spawned->GetPositionX();
        float const sy = spawned->GetPositionY();
        spawned->GetCombatManager().SetLeashingCheck([sx, sy, leashRange](Unit*, float x, float y, float z)
        {
            return sqrt((x - sx) * (x - sx) + (y - sy) * (y - sy)) > leashRange;
        });
    }

    if (stealthSpell)
    {
        uint8 visibilityGroup = VISIBILITY_ON;
        if (!ApplyTestAura(spawned, stealthSpell, visibilityGroup))
        {
            message = "Failed to apply stealth spell " + std::to_string(stealthSpell) + " to spawned creature";
            return TestResult::IMPOSSIBLE;
        }

        sLog.outString("[TestAction] Bot %s spawned creature %s (entry %u) with stealth spell %u, visibility group %u",
            bot->GetName(), spawned->GetName(), entryId, stealthSpell, uint32(visibilityGroup));
    }

    if (params.find("aggro group") != std::string::npos)
    {
        Player* victim = nullptr;
        if (Group* group = bot->GetGroup())
        {
            for (Group::member_citerator itr = group->GetMemberSlots().begin(); itr != group->GetMemberSlots().end(); ++itr)
            {
                Player* member = sObjectMgr.GetPlayer(itr->guid);
                if (!member || member == bot || !member->IsInWorld() || !sServerFacade.IsAlive(member))
                    continue;

                victim = member;
                break;
            }
        }

        if (!victim)
        {
            std::list<Player*> players;
            MaNGOS::AnyPlayerInObjectRangeCheck check(bot, 60.0f);
            MaNGOS::PlayerListSearcher<MaNGOS::AnyPlayerInObjectRangeCheck> searcher(players, check);
            Cell::VisitAllObjects(bot, searcher, 60.0f);

            for (Player* candidate : players)
            {
                if (candidate == bot || !sServerFacade.IsAlive(candidate))
                    continue;

                victim = candidate;
                break;
            }
        }

        if (!victim)
        {
            sLog.outString("[TestAction] Bot %s found no other player nearby - 'aggro group' attacks the bot instead",
                bot->GetName());
            victim = bot;
        }

        if (spawned->AI())
            spawned->AI()->AttackStart(victim);

        sLog.outString("[TestAction] Bot %s spawned creature %s (entry %u) on %s",
            bot->GetName(), spawned->GetName(), entryId, victim->GetName());
    }
    else if (params.find("aggro") != std::string::npos && spawned->AI())
        spawned->AI()->AttackStart(bot);

    if (params.find("select") != std::string::npos)
    {
        bot->SetSelectionGuid(spawned->GetObjectGuid());
        AiObjectContext* context = ai->GetAiObjectContext();
        SET_AI_VALUE(ObjectGuid, "current target", spawned->GetObjectGuid());
    }

    sLog.outString("[TestAction] Bot %s spawned creature %s (entry %u) at distance %.1f",
        bot->GetName(), spawned->GetName(), entryId, bot->GetDistance(spawned));
    return TestResult::PASS;
}

TestResult CommandSetupStealth::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    bool const self = params.find("self") != std::string::npos;

    uint32 spellId = self ? 1784 : 22766;
    size_t spellPos = params.find("spell=");
    if (spellPos != std::string::npos)
        spellId = (uint32)atoi(params.c_str() + spellPos + 6);

    if (!spellId)
    {
        message = "stealth: invalid spell id in " + params;
        return TestResult::IMPOSSIBLE;
    }

    Unit* target = nullptr;
    if (self)
        target = bot;
    else if (bot->IsInWorld() && bot->GetMap())
        target = bot->GetMap()->GetCreature(ctx.focusMobGuid);

    if (!target || !target->IsInWorld())
    {
        message = "stealth: no focus creature in world (spawn mob first)";
        return TestResult::IMPOSSIBLE;
    }

    bool const requireHeld = params.find("require held") != std::string::npos;
    if (requireHeld && !IsFocusTargetHeld(bot, ai, ctx))
    {
        AiObjectContext* context = ai->GetAiObjectContext();
        std::list<ObjectGuid> possible = context->GetValue<std::list<ObjectGuid> >("possible targets")->Get();
        std::string listed;
        for (ObjectGuid const& guid : possible)
            listed += std::to_string(guid.GetCounter()) + " ";

        message = "stealth: the bot did not hold the focus target (focus=" + std::to_string(ctx.focusMobGuid.GetCounter()) +
            " inList=" + (std::find(possible.begin(), possible.end(), ctx.focusMobGuid) != possible.end() ? "yes" : "no") +
            " friendly=" + (sServerFacade.IsFriendlyTo(target, bot) ? "yes" : "no") +
            " attackable=" + (bot->CanAttack(target) ? "yes" : "no") +
            " flags=" + std::to_string(target->GetUInt32Value(UNIT_FIELD_FLAGS)) +
            " hidden=" + (PossibleTargetsValue::IsHiddenFrom(target, bot) ? "yes" : "no") +
            " alive=" + (target->IsAlive() ? "yes" : "no") +
            " attackers=" + std::to_string(uint32(target->getAttackers().size())) +
            " inCombat=" + (bot->IsInCombat() ? "yes" : "no") +
            " distance=" + std::to_string(uint32(bot->GetDistance(target))) + "y list=" + listed + ")";
        return TestResult::IMPOSSIBLE;
    }

    uint8 visibilityGroup = VISIBILITY_ON;
    if (!ApplyTestAura(target, spellId, visibilityGroup))
    {
        message = "stealth: spell " + std::to_string(spellId) + " could not be applied to " + target->GetName();
        return TestResult::IMPOSSIBLE;
    }

    if (requireHeld)
        ctx.targetHeldSeen = true;

    WorldObject* viewPoint = bot->GetCamera().GetBody();
    bool const visible = viewPoint && target->IsVisibleForOrDetect(bot, viewPoint, true);

    message = std::string(target->GetName()) + " got spell " + std::to_string(spellId) +
        ", visibility group " + std::to_string(uint32(visibilityGroup)) +
        ", bot sees it: " + (visible ? "yes" : "no") +
        " at " + std::to_string(uint32(bot->GetDistance(target))) + "y";

    sLog.outString("[TestAction] Bot %s stealth: %s", bot->GetName(), message.c_str());
    return TestResult::PASS;
}

TestResult CommandFollowFocus::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    Creature* focus = bot->IsInWorld() && bot->GetMap() ? bot->GetMap()->GetCreature(ctx.focusMobGuid) : nullptr;
    if (!focus || !focus->IsInWorld())
    {
        message = "follow focus: no focus mob spawned yet";
        return TestResult::PENDING;
    }

    ai->ChangeStrategy("+follow,-rpg,-travel,-stay,-guard,-wander,-passive", BotState::BOT_STATE_NON_COMBAT);
    ai->ChangeStrategy("-stay,-guard,-wander", BotState::BOT_STATE_COMBAT);
    AiObjectContext* context = ai->GetAiObjectContext();
    SET_AI_VALUE(GuidPosition, "manual follow target", focus);

    return TestResult::PASS;
}

TestResult CommandKillFocus::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    Creature* focus = bot->IsInWorld() && bot->GetMap() ? bot->GetMap()->GetCreature(ctx.focusMobGuid) : nullptr;
    if (!focus)
    {
        message = "kill focus: no focus mob spawned yet";
        return TestResult::PENDING;
    }

    if (!focus->IsAlive())
    {
        message = "kill focus: focus mob already dead";
        return TestResult::PASS;
    }

    Unit::Kill(bot, focus, DIRECT_DAMAGE, nullptr, false, false);

    return TestResult::PASS;
}

TestResult CommandAwaitFocusCorpse::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    uint32 graceSeconds = 20;
    if (!params.empty())
    {
        std::string graceStr = params;
        if (TryParseUInt32Strict(graceStr, graceSeconds, message, GetName()) != TestResult::PASS)
            return TestResult::IMPOSSIBLE;
    }

    Creature* focus = bot->IsInWorld() && bot->GetMap() ? bot->GetMap()->GetCreature(ctx.focusMobGuid) : nullptr;
    if (!focus)
    {
        message = "await focus corpse: focus mob despawned";
        return TestResult::FAIL;
    }

    if (focus->IsAlive())
        return TestResult::PENDING;

    if (sServerFacade.GetDeathState(focus) == CORPSE && focus->HasFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE))
    {
        AiObjectContext* context = bot->GetPlayerbotAI()->GetAiObjectContext();
        AI_VALUE(LootObjectStack*, "available loot")->Add(focus->GetObjectGuid());
        ctx.waitTime = 0;
        message = "focus corpse lootable and registered";
        return TestResult::PASS;
    }

    if (!ctx.waitTime)
        ctx.waitTime = WorldTimer::getMSTime();

    if (WorldTimer::getMSTimeDiff(ctx.waitTime, WorldTimer::getMSTime()) < graceSeconds * 1000)
        return TestResult::PENDING;

    message = "await focus corpse: corpse never became lootable (no loot recipient?)";
    return TestResult::FAIL;
}

TestResult CommandSetValue::Execute(const std::string& params, Player* bot, PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    // Expected format: "set value <datatype> <valueName> <valueToSetTo>"
    AiObjectContext* context = bot->GetPlayerbotAI()->GetAiObjectContext();

    std::string datatype;
    std::string valueStr;

    if (TrySplitOnce(params, " ", datatype, valueStr, message, GetName()) != TestResult::PASS)
    {
        message = "Invalid format for set value: " + params;
        return TestResult::IMPOSSIBLE;
    }

    std::string valueName;
    std::string valueToSetTo;
    if (TrySplitOnce(valueStr, "=>", valueName, valueToSetTo, message, GetName()) != TestResult::PASS)
    {
        message = "Invalid format for set value: " + params;
        return TestResult::IMPOSSIBLE;
    }

    bool isAiValue = context->HasSupportedValue(valueToSetTo);

    if (datatype == "bool")
    {
        bool value = isAiValue ? AI_VALUE(bool, valueToSetTo) : (valueToSetTo == "true");
        SET_AI_VALUE(bool, valueName, value);
        return TestResult::PASS;
    }
    else if (datatype == "uint32")
    {
        uint32 value = isAiValue ? AI_VALUE(uint32, valueToSetTo) : atoi(valueToSetTo.c_str());
        SET_AI_VALUE(uint32, valueName, value);
        return TestResult::PASS;
    }
    else if (datatype == "GuidPosition")
    {
        GuidPosition value = isAiValue ? AI_VALUE(GuidPosition, valueToSetTo) : GuidPosition(valueToSetTo);
        SET_AI_VALUE(GuidPosition, valueName, value);
        return TestResult::PASS;
    }
    else if (datatype == "string")
    {
        std::string value = isAiValue ? AI_VALUE(std::string, valueToSetTo) : valueToSetTo;
        SET_AI_VALUE(std::string, valueName, value);
        return TestResult::PASS;
    }

    message = "Unsupported datatype for set value: " + datatype;
    return TestResult::IMPOSSIBLE;
}
// BL-47(a) follow-up: honest setup check for "is the giver/taker actually alive in the world".
// five_signets evidence: the bot teleported to the giver's exact coords and the travel flip fired,
// but the creature was not found by an 80-yd unit search - the run then burned 900 s on an accept
// that could never happen. This command fails fast instead. Usage:
//   "require creature alive <location> [yd]"   (yd defaults to 300; searches around the bot)
TestResult CommandRequireCreatureAlive::Execute(const std::string& params, Player* bot,
                    PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    std::string locName = params;
    float radius = 300.0f;

    // Optional trailing numeric radius: "<location> <yd>"
    size_t lastSpace = locName.find_last_of(" \t");
    if (lastSpace != std::string::npos)
    {
        std::string maybeRadius = locName.substr(lastSpace + 1);
        if (!maybeRadius.empty() && std::all_of(maybeRadius.begin(), maybeRadius.end(), ::isdigit))
        {
            radius = (float)atoi(maybeRadius.c_str());
            if (radius <= 0.0f)
                radius = 300.0f;
            locName = locName.substr(0, lastSpace);
        }
    }

    // Trim leading whitespace left over from the command-name split.
    size_t nameStart = locName.find_first_not_of(" \t");
    if (nameStart == std::string::npos)
    {
        message = "require creature alive: missing location";
        return TestResult::IMPOSSIBLE;
    }
    locName = locName.substr(nameStart);

    GuidPosition loc;
    if (!TestRegistry::ParseLocation(locName, loc))
    {
        message = "Invalid location: " + locName;
        return TestResult::IMPOSSIBLE;
    }

    if (!loc || !loc.IsCreature() || !loc.GetEntry())
    {
        // GameObject locations (rare givers/takers) are not covered by this check - skip honestly.
        message = "Location " + locName + " is not a creature - alive check skipped";
        return TestResult::PASS;
    }

    uint32 entry = loc.GetEntry();

    std::list<Creature*> found;
    MaNGOS::NearestCreatureEntryWithLiveStateInObjectRangeCheck checker(*bot, entry, true, false, radius);
    MaNGOS::CreatureListSearcher<MaNGOS::NearestCreatureEntryWithLiveStateInObjectRangeCheck> searcher(found, checker);
    Cell::VisitAllObjects(bot, searcher, radius);

    if (found.empty())
    {
        message = "Creature " + std::to_string(entry) + " (" + locName + ") not found ALIVE within "
            + std::to_string((uint32)radius) + " yd of the bot - giver/taker missing from the world";
        return TestResult::ABORT;
    }

    Creature* creature = found.front();
    std::ostringstream out;
    out << "Creature " << entry << " (" << (creature->GetName() ? creature->GetName() : "?")
        << ") alive at " << (uint32)bot->GetDistance(creature) << " yd";
    message = out.str();
    return TestResult::PASS;
}

namespace
{
    std::string TrimSpaces(const std::string& value)
    {
        const size_t begin = value.find_first_not_of(" \t");

        if (begin == std::string::npos)
            return "";

        const size_t end = value.find_last_not_of(" \t");
        return value.substr(begin, end - begin + 1);
    }
}

TestResult CommandSetupTransportMode::Execute(const std::string& params, Player* bot, PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    const std::string value = TrimSpaces(params);

    if (value == "default" || value == "none" || value == "off")
    {
        sRandomPlayerbotMgr.SetValue(bot, "transport_mode", 0, "", 0);
        return TestResult::PASS;
    }

    if (value.size() != 1 || value[0] < '0' || value[0] > '2')
    {
        message = "Invalid transport mode: '" + value + "' (expected 0, 1, 2 or default)";
        return TestResult::IMPOSSIBLE;
    }

    sRandomPlayerbotMgr.SetValue(bot, "transport_mode", (uint32)(value[0] - '0') + 1, "", 0x7FFFFFFF);
    return TestResult::PASS;
}

TestResult CommandSetupBoardTransport::Execute(const std::string& params, Player* bot, PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    const std::string value = TrimSpaces(params);
    uint32 entry = 0;

    if (value != "nearest" && !value.empty())
    {
        if (value.find_first_not_of("0123456789") != std::string::npos)
        {
            message = "Invalid transport entry: '" + value + "' (expected an entry or nearest)";
            return TestResult::IMPOSSIBLE;
        }

        entry = (uint32)atol(value.c_str());
    }

    WorldPosition botPos(bot);
    std::set<GenericTransport*> found = entry ? botPos.getTransports(entry) : botPos.getTransports();

    GenericTransport* nearest = nullptr;
    float nearestDistance = 0.0f;

    for (GenericTransport* transport : found)
    {
        const float distance = botPos.distance(transport);

        if (!nearest || distance < nearestDistance)
        {
            nearest = transport;
            nearestDistance = distance;
        }
    }

    if (!nearest || nearestDistance > 150.0f)
        return TestResult::PENDING;

    if (bot->GetTransport() == nearest)
        return TestResult::PASS;

    WorldPosition stop;

    Transport* scheduled = dynamic_cast<Transport*>(nearest);

    if (scheduled && !scheduled->GetKeyFrames().empty() && !MovementAction::TransportAtStop(nearest, stop))
        return TestResult::PENDING;

    if (!MovementAction::MoveOnTransport(ai, nearest, true, stop, WorldPosition()))
        return TestResult::PENDING;

    return TestResult::PASS;
}
