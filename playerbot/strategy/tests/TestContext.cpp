#include "TestContext.h"
#include "playerbot/PlayerbotMgr.h"
#include "playerbot/RandomPlayerbotMgr.h"

using namespace ai;

void TestContext::Reset()
{
    script.clear();
    pc = 0;
    observing = false;
    testStartTime = 0;
    monitorTime = 0;
    waitTime = 0;
    monitors.clear();
    deferredCleanups.clear();
    cleanupPc = 0;
    cleanupPrepared = false;
    combatSeen = false;
    tankTargetLoose = false;
    tankTargetLogged = false;
    whoResponded = false;
    result = TestResult::PENDING;
    resultMessage.clear();
    testName.clear();
    testStartPosition = WorldPosition();
    destinationPosition = GuidPosition();
    partyXpStart = 0;
    partyXpCaptured = false;
    travelCopyTitle.clear();
    observedDeadMobs.clear();
    resurrectMapId = 0;
    resurrectX = resurrectY = resurrectZ = 0.0f;
    hasResurrectRequest = false;
    groupMembersSeenOnMap.clear();

    for (ObjectGuid const& guid : spawnedBots)
    {
        if (guid && guid.IsPlayer())
        {
            sRandomPlayerbotMgr.DeleteBotDeferred(guid, true);
        }
    }
    spawnedBots.clear();

    if (spawnRequest)
        spawnRequest->cancelled.store(true, std::memory_order_release);

    spawnRequest.reset();
    deliveredGroupMembers.clear();
    groupOnMapExpected = 0;
    lootStackSeen = false;
    actionSpamArmed = false;
    targetHeldSeen = false;
    transportRideMs.clear();
    transportRideCredited = 0;
    transportRideOnLastTick = false;
    transportRideLastPos = WorldPosition();
    transportRideLastAtStop = false;
    transportLeaveTick = 0;
    transportLeaveAtStop = false;
    transportLeftAway = false;
}

void TestContext::RecordDeliveredGroupMember(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(groupDeliveryMutex);
    deliveredGroupMembers.insert(guid);
}

std::set<ObjectGuid> TestContext::GetDeliveredGroupMembers()
{
    std::lock_guard<std::mutex> lock(groupDeliveryMutex);
    return deliveredGroupMembers;
}