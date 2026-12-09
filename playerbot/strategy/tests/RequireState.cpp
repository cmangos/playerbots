#include "playerbot/playerbot.h"
#include "RequireState.h"
#include "playerbot/AiFactory.h"
#include "playerbot/TravelMgr.h"

using namespace ai;

TestResult RequireBotIs::Execute(const std::string& params, Player* bot,
            PlayerbotAI* ai, TestContext& ctx, std::string& message)
{

    std::vector<std::string> args = Qualified::getMultiQualifiers(params, " ");
    for (const auto& arg : args)
    {
        std::string key;
        std::string value;
        if (TrySplitOnce(arg, "=", key, value, message, GetName()) != TestResult::PASS)
            return TestResult::IMPOSSIBLE;

        if (key == "level")
        {
            uint32 expectedLevel = 0;
            if (TryParseUInt32Strict(value, expectedLevel, message, GetName()) != TestResult::PASS)
                return TestResult::IMPOSSIBLE;

            if (bot->GetLevel() != expectedLevel)
            {
                return TestResult::FAIL;
            }
        }
        else if (key == "class")
        {
            uint32 expectedClass = ChatHelper::parseClass(value);
            if (!expectedClass)
            {
                return TestResult::FAIL;
            }

            if (bot->getClass() != expectedClass)
            {
                return TestResult::FAIL;
            }
        }
        else if (key == "race")
        {
            uint32 expectedRace = ChatHelper::parseRace(value);
            if (!expectedRace)
            {
                return TestResult::FAIL;
            }

            if (bot->getRace() != expectedRace)
            {
                return TestResult::FAIL;
            }
        }
        else if (key == "role")
        {
            BotRoles expectedRole = ChatHelper::parseRole(value);
            if (expectedRole == BOT_ROLE_NONE)
            {
                return TestResult::FAIL;
            }

            BotRoles actualRole = AiFactory::GetPlayerRoles(bot);
            if ((actualRole & expectedRole) != expectedRole)
            {
                return TestResult::FAIL;
            }
        }
        else if (key == "faction")
        {
            Team expectedTeam = ChatHelper::parseTeam(value);
            if (expectedTeam == TEAM_BOTH_ALLOWED) // unknown faction string
            {
                return TestResult::FAIL;
            }

            if (bot->GetTeam() != expectedTeam)
            {
                return TestResult::FAIL;
            }
        }
    }

    return TestResult::PASS;
}

TestResult RequireEquip::Execute(const std::string& params, Player* bot, PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    std::string key;
    std::string value;
    if (TrySplitOnce(params, "=", key, value, message, GetName()) != TestResult::PASS)
        return TestResult::IMPOSSIBLE;

    uint32 itemId = 0;
    if (TryParseUInt32Strict(value, itemId, message, GetName()) != TestResult::PASS)
        return TestResult::IMPOSSIBLE;

    uint32 slotId = ChatHelper::parseSlot(key);

    if (!slotId)
    {
        for (uint8 slot = 0; slot < EQUIPMENT_SLOT_END; ++slot)
        {
            Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (item->GetProto()->ItemId == slotId)
                return TestResult::PASS;
        }

        message = "Expected " + value + " in " + key + " but item was not found in equipment.";

        return TestResult::FAIL;
    }
    else
    {
        Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slotId);

        if (!item)
        {
            message = "Expected " + value + " in " + key + " but slot was empty.";
            return TestResult::FAIL;
        }

        if (item->GetProto()->ItemId != itemId)
        {
            message = "Expected " + value + " in " + key + " but slot had item " + std::to_string(item->GetProto()->ItemId);
            return TestResult::FAIL;
        }
    }

    return TestResult::PASS;
}

        
TestResult RequireTravelCopy::Execute(const std::string& params, Player* bot,
            PlayerbotAI* ai, TestContext& ctx, std::string& message)
{
    if (ctx.travelCopyTitle.empty())
    {
        message = "No travel destination was copied before this check";
        return TestResult::IMPOSSIBLE;
    }

    if (ctx.spawnedBots.empty())
    {
        message = "require travel copy needs a spawned bot";
        return TestResult::IMPOSSIBLE;
    }

    Player* spawned = sObjectMgr.GetPlayer(ctx.spawnedBots.front());
    if (!spawned || !spawned->IsInWorld() || !spawned->GetPlayerbotAI())
        return TestResult::PENDING;

    TravelTarget* copyTarget = spawned->GetPlayerbotAI()->GetAiObjectContext()->GetValue<TravelTarget*>("travel target")->Get();
    TravelDestination* destination = copyTarget ? copyTarget->GetDestination() : nullptr;
    if (!destination)
    {
        message = "The copy lost its destination when the owner moved on";
        return TestResult::FAIL;
    }

    std::string title = destination->GetTitle();
    if (title != ctx.travelCopyTitle)
    {
        message = "The copy reads " + title + " where " + ctx.travelCopyTitle + " was copied";
        return TestResult::FAIL;
    }

    TemporaryTravelDestination* temporary = dynamic_cast<TemporaryTravelDestination*>(destination);
    if (!temporary)
    {
        message = "The copy holds a destination that is not temporary";
        return TestResult::FAIL;
    }

    AiObjectContext* context = ai->GetAiObjectContext();
    TravelTarget* hostTarget = AI_VALUE(TravelTarget*, "travel target");
    if (hostTarget && hostTarget->GetDestination() == destination)
    {
        message = "The host still holds the copied destination, so the copy is not tested";
        return TestResult::FAIL;
    }

    if (!temporary->weak_from_this().lock())
    {
        message = "The copy does not keep its destination alive";
        return TestResult::FAIL;
    }

    return TestResult::PASS;
}
