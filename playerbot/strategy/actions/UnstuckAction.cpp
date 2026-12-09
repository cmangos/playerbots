#include "playerbot/playerbot.h"
#include "UnstuckAction.h"
#include "playerbot/TravelMgr.h"
#include "playerbot/strategy/values/LastMovementValue.h"
#include "playerbot/strategy/values/QuestValues.h"

namespace
{
    std::string TravelPurposeName(TravelDestinationPurpose purpose)
    {
        auto it = TravelDestinationPurposeName.find(purpose);
        if (it != TravelDestinationPurposeName.end())
            return it->second;

        return std::to_string((uint32)purpose);
    }

    std::string StuckInputs(PlayerbotAI* ai)
    {
        AiObjectContext* context = ai->GetAiObjectContext();
        Player* bot = ai->GetBot();

        TravelTarget* travel = AI_VALUE(TravelTarget*, "travel target");

        std::ostringstream out;
        out << "still=" << AI_VALUE2(uint32, "time since last change", "current position");
        out << ";moved10=" << AI_VALUE2(uint32, "distance moved since", 10 * MINUTE);
        out << ";xpAge=" << AI_VALUE2(uint32, "time since last change", "experience");
        out << ";progAge=" << AI_VALUE2(uint32, "time since last change", "progress");
        out << ";combatAge=" << AI_VALUE2(uint32, "time since last change", "combat::self target");
        out << ";travel=";

        if (travel && travel->GetDestination())
            out << (uint32)travel->GetStatus() << ":" << TravelPurposeName(travel->GetDestination()->GetPurpose());
        else
            out << "none";

        out << ";rpg=" << (AI_VALUE(GuidPosition, "rpg target") ? 1 : 0);
        out << ";order=" << ((ai->HasStrategy("stay", BotState::BOT_STATE_NON_COMBAT) || ai->HasStrategy("guard", BotState::BOT_STATE_NON_COMBAT)) ? 1 : 0);
        out << ";ride=" << (AI_VALUE(LastMovement&, "last movement").ride.active() ? 1 : 0);
        out << ";lvl=" << (uint32)bot->GetLevel();
        out << ";max=" << ((uint32)bot->GetLevel() >= sWorld.getConfig(CONFIG_UINT32_MAX_PLAYER_LEVEL) ? 1 : 0);
        out << ";quest=" << (NeedQuestObjectiveValue::HasIncompleteObjective(ai) ? 1 : 0);
        out << ";kills10=" << ai->GetKillCount(10 * MINUTE);

        return out.str();
    }
}

bool UnstuckAction::Execute(Event& event)
{
    std::string source = event.getSource();
    Player* bot = ai->GetBot();
    Player* master = ai->GetMaster();

    for (const char* check : { "move stuck", "move long stuck", "combat stuck", "combat long stuck" })
    {
        if (source.find(check) != std::string::npos)
        {
            ai->MarkStuckRearmed(check);
            break;
        }
    }

    if (sPlayerbotAIConfig.hasLog("bot_events.csv"))
        sPlayerbotAIConfig.logEvent(ai, "Unstuck", source.empty() ? "none" : source, StuckInputs(ai));

    // Default action if no specific source is matched
    if (source.empty())
    {
        ai->TellDebug(master, "Unstuck: No specific source, resetting.", "debug unstuck");
        return ai->DoSpecificAction("reset", event, true);
    }

    // Handle move stuck scenarios
    if (source.find("move stuck") != std::string::npos)
    {
        ai->TellDebug(master, "Unstuck: Move stuck detected, resetting.", "debug unstuck");
        return ai->DoSpecificAction("reset", event, true);
    }

    // Handle long move stuck scenarios
    if (source.find("move long stuck") != std::string::npos)
    {
        ai->TellDebug(master, "Unstuck: Long move stuck detected, attempting hearthstone or repop.", "debug unstuck");
        if (AI_VALUE2(bool, "action useful", "hearthstone") && bot->IsAlive())
        {
            return ai->DoSpecificAction("hearthstone", event, true);
        }
        else
        {
            return ai->DoSpecificAction("repop", event, true);
        }
    }

    // Handle combat stuck scenarios
    if (source.find("combat stuck") != std::string::npos)
    {
        ai->TellDebug(master, "Unstuck: Combat stuck detected, resetting position.", "debug unstuck");
        return ai->DoSpecificAction("reset", event, true);
    }

    // Handle long combat stuck scenarios
    if (source.find("combat long stuck") != std::string::npos)
    {
        ai->TellDebug(master, "Unstuck: Long combat stuck detected, attempting hearthstone or repop.", "debug unstuck");
        if (AI_VALUE2(bool, "action useful", "hearthstone") && bot->IsAlive())
        {
            return ai->DoSpecificAction("hearthstone", event, true);
        }
        else
        {
            return ai->DoSpecificAction("repop", event, true);
        }
    }

    // Fallback to reset if no specific condition is met
    ai->TellDebug(master, "Unstuck: Fallback to reset action.", "debug unstuck");
    return ai->DoSpecificAction("reset", event, true);
}

bool DropStandoffAction::Execute(Event& event)
{
    ai->TellDebug(ai->GetMaster(), "Standoff: no damage exchanged while stationary, dropping combat.", "debug unstuck");

    bot->AttackStop();
    bot->SetSelectionGuid(ObjectGuid());
    SET_AI_VALUE(ObjectGuid, "current target", ObjectGuid());
    SET_AI_VALUE(ObjectGuid, "old target", ObjectGuid());
    SET_AI_VALUE(ObjectGuid, "attack target", ObjectGuid());
    bot->CombatStop();

    return true;
}

bool ReleaseStuckMovementAction::Execute(Event& event)
{
    Unit* currentTarget = ai->GetUnit(AI_VALUE(ObjectGuid, "current target"));

    if (currentTarget)
    {
        std::string dropMsg = "Stuck movement: dropping unreachable target ";
        dropMsg += currentTarget->GetName();
        dropMsg += " (";
        dropMsg += std::to_string((uint32)currentTarget->GetDistance(bot));
        dropMsg += " yd, victim ";
        dropMsg += currentTarget->GetVictim() ? currentTarget->GetVictim()->GetName() : "none";
        dropMsg += ")";
        ai->TellDebug(ai->GetMaster(), dropMsg, "debug unstuck");

        ai->SetStuckDroppedTarget(currentTarget->GetObjectGuid());

        SET_AI_VALUE(ObjectGuid, "old target", currentTarget->GetObjectGuid());
        SET_AI_VALUE(ObjectGuid, "current target", ObjectGuid());
        if (AI_VALUE(ObjectGuid, "attack target") == currentTarget->GetObjectGuid())
            SET_AI_VALUE(ObjectGuid, "attack target", ObjectGuid());

        bot->SetSelectionGuid(ObjectGuid());
        bot->AttackStop();
    }

    RESET_AI_VALUE(GuidPosition, "rpg target");

    return true;
}
