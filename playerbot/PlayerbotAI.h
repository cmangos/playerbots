#pragma once
#include "PlayerbotMgr.h"
#include "PlayerbotAIBase.h"
#include "strategy/AiObjectContext.h"
#include "strategy/ReactionEngine.h"
#include "strategy/ExternalEventHelper.h"
#include "ChatFilter.h"
#include "PlayerbotSecurity.h"
#include "PlayerbotTextMgr.h"
#include "BotState.h"
#include "PlayerTalentSpec.h"
#include <stack>
#include <deque>
#include <functional>
#include <future>
#include "strategy/IterateItemsMask.h"
#include "RandomPlayerbotMgr.h"

class Player;
class PlayerbotMgr;
class ChatHandler;
class Group;

using namespace ai;

bool IsAlliance(uint8 race);

// Bounded per-bot record of executed actions/reactions (populated by ActionHistoryListener).
struct ActionHistoryEntry
{
    uint32 tick = 0;            // per-bot AI update counter
    uint32 timeMs = 0;          // WorldTimer::getMSTime() at execution
    uint32 elapsedMs = 0;       // execution duration
    uint32 targetCounter = 0;   // current target guid counter at execution
    uint32 mapId = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    bool executed = false;
    bool reaction = false;
    std::string action;
};

class PlayerbotAI;

// Records every action the engines actually attempt into the owning bot's history.
// Attached to the normal engines and to the reaction engine (two instances, so entries
// can be tagged as reactions); looks after itself via Engine's listener ownership.
class ActionHistoryListener : public ActionExecutionListener
{
public:
    ActionHistoryListener(PlayerbotAI* ai, bool reaction) : ai(ai), reaction(reaction) {}

    virtual bool Before(Action* action, const Event& event) override;
    virtual bool AllowExecution(Action* action, const Event& event) override { return true; }
    virtual void After(Action* action, bool executed, const Event& event) override;
    virtual bool OverrideResult(Action* action, bool executed, const Event& event) override { return executed; }

private:
    PlayerbotAI* ai;
    bool reaction;
    uint32 startMs = 0;
};

class PlayerbotChatHandler: protected ChatHandler
{
public:
    explicit PlayerbotChatHandler(Player* pMasterPlayer) : ChatHandler(pMasterPlayer->GetSession()) {}
    void sysmessage(std::string str) { SendSysMessage(str.c_str()); }
    uint32 extractQuestId(std::string str);
    uint32 extractSpellId(std::string str)
    {
        // Thread-safe implementation: avoids strtok-based ChatHandler::Extract*
        // functions which are not safe for concurrent use from map worker threads.

        // Check for spell link: |cXXXXXXXX|Hspell:ID|h[...]|h|r
        size_t pos = str.find("|Hspell:");
        if (pos != std::string::npos)
            return static_cast<uint32>(strtoul(str.c_str() + pos + 8, nullptr, 10));

        // Check for enchant link: |cXXXXXXXX|Henchant:ID|h[...]|h|r
        pos = str.find("|Henchant:");
        if (pos != std::string::npos)
            return static_cast<uint32>(strtoul(str.c_str() + pos + 10, nullptr, 10));

        // Note: talent links (|Htalent:ID,RANK|) require DBC lookup not
        // available here; they are not expected from bot spell qualifiers.

        // Try parsing as plain number
        if (!str.empty() && str[0] >= '0' && str[0] <= '9')
            return static_cast<uint32>(strtoul(str.c_str(), nullptr, 10));

        return 0;
    }
    uint32 extractCreatureId(std::string str)
    {
        char* source = (char*)str.c_str();
        uint32 id;
        if (ExtractUInt32(&source, id))
            return id;
            
        return 0;
    }
};

class ChannelAcces
{
public:    
    struct PlayerInfo
    {
        ObjectGuid player;
        uint8 flags;       
    };

    typedef std::map<ObjectGuid, PlayerInfo> PlayerList;

    bool IsOn(ObjectGuid who) const { return m_players.find(who) != m_players.end(); }    
    std::string                 m_name;
    std::string                 m_password;
    ObjectGuid                  m_ownerGuid;
    PlayerList                  m_players;
    GuidSet                     m_banned;
    const ChatChannelsEntry* m_entry = nullptr;
    bool                        m_announcements = false;
    bool                        m_moderation = false;
    uint8                       m_flags = 0x00;
    // Custom features:
    bool                        m_static = false;
    bool                        m_realmzone = false;
};

namespace ai
{
    class WorldPosition;
    class GuidPosition;
    class IterateItemsVisitor;
    class FindItemVisitor;

	class MinValueCalculator {
	public:
		MinValueCalculator(float def = 0.0f) {
			param = NULL;
			minValue = def;
		}

	public:
		void probe(float value, void* p) {
			if (!param || minValue >= value) {
				minValue = value;
				param = p;
			}
		}

	public:
		void* param;
		float minValue;
	};
};

enum ImportantAreaId
{
    CITY = 3459
};

enum ChatChannelId
{
    GENERAL = 1,
    TRADE = 2,
    LOCAL_DEFENSE = 22,
    WORLD_DEFENSE = 23,
#ifdef MANGOSBOT_ZERO
    //Yes, for 1.12 it is 24
    LOOKING_FOR_GROUP = 24,
#else
    LOOKING_FOR_GROUP = 26,
#endif
    GUILD_RECRUITMENT = 25,
};

enum ChatChannelSource
{
    SRC_GUILD,
    SRC_WORLD,
    SRC_GENERAL,
    SRC_TRADE,
    SRC_LOOKING_FOR_GROUP,
    SRC_LOCAL_DEFENSE,
    SRC_WORLD_DEFENSE,
    SRC_GUILD_RECRUITMENT,

    SRC_SAY,
    SRC_WHISPER,
    SRC_EMOTE,
    SRC_TEXT_EMOTE,
    SRC_YELL,

    SRC_PARTY,
    SRC_RAID,

    SRC_UNDEFINED
};

enum HealingItemDisplayId
{
   HEALTHSTONE_DISPLAYID = 8026,
   MAJOR_HEALING_POTION = 24152,
   WHIPPER_ROOT_TUBER = 21974,
   NIGHT_DRAGON_BREATH = 21975,
   LIMITED_INVULNERABILITY_POTION = 24213,
   GREATER_DREAMLESS_SLEEP_POTION = 17403,
   SUPERIOR_HEALING_POTION = 15714,
   CRYSTAL_RESTORE = 2516,
   DREAMLESS_SLEEP_POTION = 17403,
   GREATER_HEALING_POTION = 15713,
   HEALING_POTION = 15712,
   LESSER_HEALING_POTION = 15711,
   DISCOLORED_HEALING_POTION = 15736,
   MINOR_HEALING_POTION = 15710,
   VOLATILE_HEALING_POTION = 24212,
   SUPER_HEALING_POTION = 37807,
   CRYSTAL_HEALING_POTION = 47132,
   FEL_REGENERATION_POTION = 37864,
   MAJOR_DREAMLESS_SLEEP_POTION = 37845,
};

enum RoguePoisonDisplayId
{
   DEADLY_POISON_DISPLAYID = 13707,
   CRIPPLING_POISON_DISPLAYID = 13708,
   CRIPPLING_POISON_DISPLAYID_II = 2947,
   MIND_POISON_DISPLAYID = 13709,
   INSTANT_POISON_DISPLAYID = 13710,
#ifdef MANGOSBOT_ZERO
   WOUND_POISON_DISPLAYID = 13708
#else
   WOUND_POISON_DISPLAYID = 37278
#endif
};

enum SharpeningStoneDisplayId
{
   ROUGH_SHARPENING_DISPLAYID = 24673,
   COARSE_SHARPENING_DISPLAYID = 24674,
   HEAVY_SHARPENING_DISPLAYID = 24675,
   SOLID_SHARPENING_DISPLAYID = 24676,
   DENSE_SHARPENING_DISPLAYID = 24677,
   CONSECRATED_SHARPENING_DISPLAYID = 24674,    // will not be used because bot can not know if it will face undead targets
   ELEMENTAL_SHARPENING_DISPLAYID = 21072,
   FEL_SHARPENING_DISPLAYID = 39192,
   ADAMANTITE_SHARPENING_DISPLAYID = 39193,
};

enum WeightStoneDisplayId
{
   ROUGH_WEIGHTSTONE_DISPLAYID = 24683,
   COARSE_WEIGHTSTONE_DISPLAYID = 24684,
   HEAVY_WEIGHTSTONE_DISPLAYID = 24685,
   SOLID_WEIGHTSTONE_DISPLAYID = 24686,
   DENSE_WEIGHTSTONE_DISPLAYID = 24687,
   FEL_WEIGHTSTONE_DISPLAYID = 39548,
   ADAMANTITE_WEIGHTSTONE_DISPLAYID = 39549,
};

#ifdef MANGOSBOT_ZERO
// m_zero
enum WizardOilDisplayId
{
    MINOR_WIZARD_OIL = 33194,
    LESSER_WIZARD_OIL = 33450,
    BRILLIANT_WIZARD_OIL = 33452,
    WIZARD_OIL = 33451,
    SUPERIOR_WIZARD_OIL = 47904,
    /// Blessed Wizard Oil = 26865,//scourge inv
};
// m_zero
enum ManaOilDisplayId
{
    MINOR_MANA_OIL = 33453,
    LESSER_MANA_OIL = 33454,
    BRILLIANT_MANA_OIL = 33455,
    SUPERIOR_MANA_OIL = 36862,
};
#else
enum WizardOilDisplayId
{
   MINOR_WIZARD_OIL     = 9731,
   LESSER_WIZARD_OIL    = 47903,
   BRILLIANT_WIZARD_OIL = 47901,
   WIZARD_OIL           = 47905,
   SUPERIOR_WIZARD_OIL  = 47904,
  /// Blessed Wizard Oil = 26865,//scourge inv
};

enum ManaOilDisplayId
{
   MINOR_MANA_OIL       = 34492,
   LESSER_MANA_OIL      = 47902,
   BRILLIANT_MANA_OIL   = 41488,
   SUPERIOR_MANA_OIL    = 36862,
};
#endif

enum ShieldWardDisplayId
{
   LESSER_WARD_OFSHIELDING = 38759,
   GREATER_WARD_OFSHIELDING = 38760,
};

enum class BotTypeNumber : uint8
{
    ACTIVITY_TYPE_NUMBER = 1,
    GROUPER_TYPE_NUMBER = 2,
    GUILDER_TYPE_NUMBER = 3,
    CHATFILTER_NUMBER = 4 ,
    DUMMY_ATTACK_NUMBER = 5, 
    RPG_PHASE_NUMBER = 6,
    RPG_STYLE_NUMBER = 7,
    WORLD_PVP_LOCATION = 8
};

enum class GrouperType : uint8
{
    SOLO = 0,
    MEMBER = 1,
    LEADER_2 = 2,
    LEADER_3 = 3,
    LEADER_4 = 4,
    LEADER_5 = 5,
#ifndef MANGOSBOT_ZERO
    RAIDER_10 = 10,
    RAIDER_MAX = 25
#else
    RAIDER_20 = 20,
    RAIDER_MAX = 40
#endif
};

enum class GuilderType : uint8
{
    SOLO = 0,
    TINY = 30,
    SMALL = 50,
    MEDIUM = 70,
    LARGE = 120,
    MASSIVE = 250
};

enum class ActivePiorityType : uint8
{
    IS_REAL_PLAYER = 0,
    HAS_REAL_PLAYER_MASTER = 1,
    IN_GROUP_WITH_REAL_PLAYER,
    IS_RUNNING_TEST,
    IN_BATTLEGROUND,
    IN_INSTANCE,
    VISIBLE_FOR_PLAYER,
    IS_ALWAYS_ACTIVE,
    IN_COMBAT,
    IN_BG_QUEUE,
    IN_LFG,
    NEARBY_PLAYER,
    PLAYER_FRIEND,
    PLAYER_GUILD,
    NO_PATH,
    IN_ACTIVE_AREA,
    IN_ACTIVE_MAP,
    IN_INACTIVE_MAP,
    IN_EMPTY_SERVER,
    MAX_TYPE
};

enum ActivityType
{
    GRIND_ACTIVITY = 1,
    RPG_ACTIVITY = 2,
    TRAVEL_ACTIVITY = 3,
    OUT_OF_PARTY_ACTIVITY = 4,
    PACKET_ACTIVITY = 5,
    DETAILED_MOVE_ACTIVITY = 6,
    PARTY_ACTIVITY = 7,
    REACT_ACTIVITY = 8,
    ALL_ACTIVITY = 9,
    MAX_ACTIVITY_TYPE
};

class PacketHandlingHelper
{
public:
    void AddHandler(uint16 opcode, std::string handler, bool shouldDelay = false);
    void Handle(ExternalEventHelper &helper);
    void AddPacket(const WorldPacket& packet);

private:
    std::map<uint16, std::string> handlers;
    std::map<uint16, bool> delay;
    std::stack<WorldPacket> queue;
    std::mutex m_botPacketMutex;
};

class ChatCommandHolder
{
public:
    ChatCommandHolder(std::string command, Player* owner = NULL, uint32 type = CHAT_MSG_WHISPER, time_t time = 0) : command(command), owner(owner), type(type), time(time) {}
    ChatCommandHolder(ChatCommandHolder const& other)
    {
        this->command = other.command;
        this->owner = other.owner;
        this->type = other.type;
        this->time = other.time;
    }

public:
    std::string GetCommand() { return command; }
    Player* GetOwner() { return owner; }
    uint32 GetType() { return type; }
    time_t GetTime() { return time; }

private:
    std::string command;
    Player* owner;
    uint32 type;
    time_t time;
};

class PlayerbotAI : public PlayerbotAIBase
{
public:
	PlayerbotAI();
	PlayerbotAI(Player* bot);
	virtual ~PlayerbotAI();

    virtual void UpdateAI(uint32 elapsed, bool minimal = false);

    void HandleCommands();
private:
    void UpdateAIInternal(uint32 elapsed, bool minimal = false) override;
public:    
    static std::string BotStateToString(BotState state);

    // Runs action(target) on the thread that owns target's map. This AI's bot is the player whose
    // map thread we are currently running on (the acting bot). If the acting bot and the target
    // are on the same map (or target is the acting bot), the action runs inline. Otherwise the
    // target belongs to a different map and the action is queued to the world thread messager,
    // which is executed while all map updater threads are idle. This prevents mutating another
    // map's player (teleports, resets, ...) from a foreign map thread.
    void RunOnOwningThread(Player* target, std::function<void(Player*)> action);

    // Groups, guilds, arena teams and instances are shared with players of other
    // maps: the code that writes them runs in the world thread, while no map is
    // updating. On the world thread the function runs at once; from a map thread
    // it runs at the start of the next world update, on the bot found again by
    // guid, so it captures values only.
    void RunInWorldThread(std::function<void(Player*)> function);

    // Runs the named action in the world thread, with a copy of the event whose
    // owner is found again by guid. Returns false on the world thread, where the
    // caller goes on with the action.
    bool RunActionInWorldThread(const std::string& name, Event& event);

    // The world thread is the one that updates the bot sessions
    static void SetWorldThread();
    static bool IsWorldThread();

    // Uses the normal summon path: sets the summon point and sends SMSG_SUMMON_REQUEST so the
    // target accepts and teleports itself on its own map thread. Works for bots and real players.
    // Returns false when target cannot accept a summon (dead, in combat, no session) and the
    // caller should fall back to a direct teleport.
    static bool SendSummonRequest(Player* summoner, Player* target);
    static bool SendSummonRequest(Player* summoner, Player* target, uint32 mapId, float x, float y, float z);

    // Uses the normal resurrect path: creates a resurrect request for a dead target. Because the
    // caster is a player, core's ResurrectUsingRequestDataInit teleports the target to the given
    // location before resurrecting it. The target accepts and does all of it on its own map thread.
    // Returns false if the target is alive, already has a pending request, or no rez spell resolves.
    static bool SendResurrectRequest(Player* summoner, Player* target, uint32 mapId, float x, float y, float z);
    std::string GetDefaultMovementStrategy();
    void EnsureDefaultMovementStrategy(Player* requester = nullptr);
	std::string HandleRemoteCommand(std::string command);
    void HandleCommand(uint32 type, const std::string& text, Player& fromPlayer, const uint32 lang = LANG_UNIVERSAL);
    void QueueChatResponse(uint32 msgType, ObjectGuid guid1, ObjectGuid guid2, std::string message, std::string chanName, std::string name, bool noDelay = false);
	void HandleBotOutgoingPacket(const WorldPacket& packet);
    void HandleMasterIncomingPacket(const WorldPacket& packet);
    void HandleMasterOutgoingPacket(const WorldPacket& packet);
	void HandleTeleportAck();
    static bool IsDrivingVehicle(Player* player);
    static bool NeedsVehicleDetach(Player* player);
    static bool DetachFromVehicle(Player* player);
    static bool TeleportSafe(Player* who, uint32 mapId, float x, float y, float z, float o, uint32 options = 0);
    static bool TeleportSafe(Player* who, WorldPosition const& pos, uint32 options = 0);
    static bool IsTeleportSpell(uint32 spellId);
    void ChangeEngine(BotState type);
    void DoNextAction(bool minimal = false);
    bool CanDoSpecificAction(const std::string& name, bool isUseful = true, bool isPossible = true);
    virtual bool DoSpecificAction(const std::string& name, Event event = Event(), bool silent = false);
    void ChangeStrategy(const std::string& name, BotState type);
    void SaveCombatOrders(bool preserveExisting = false);
    bool RestoreCombatOrders();
    void PrintStrategies(Player* requester, BotState type);
    void ClearStrategies(BotState type);
    std::list<std::string_view> GetStrategies(BotState type);
    bool ContainsStrategy(StrategyType type);
    bool HasStrategy(const std::string& name, BotState type);
    template<class T>
    T* GetStrategy(const std::string& name, BotState type);
    BotState GetState() { return currentState; };
    void SetActionHistorySize(uint32 size);
    uint32 GetActionHistorySize() const { return actionHistorySize; }
    const std::deque<ActionHistoryEntry>& GetActionHistory() const { return actionHistory; }
    void ClearActionHistory() { actionHistory.clear(); }
    void RecordActionHistory(Action* action, bool executed, bool reaction, uint32 elapsedMs);
    uint32 GetAITick() const { return aiTick; }
    void ResetStrategies(bool autoLoad = true);
    void ReInitCurrentEngine();
    void Reset(bool full = false);
    static bool IsTank(Player* player, bool inGroup = true);
    static bool IsHeal(Player* player, bool inGroup = true);
    bool IsRanged(Player* player, bool inGroup = true);
    bool IsMelee(Player* player, bool inGroup = true);
    Creature* GetCreature(ObjectGuid guid) const;
    Creature* GetAnyTypeCreature(ObjectGuid guid) const;
    Unit* GetUnit(ObjectGuid guid);
    static Unit* GetUnit(CreatureDataPair const* creatureDataPair);
    GameObject* GetGameObject(ObjectGuid guid);
    static GameObject* GetGameObject(GameObjectDataPair const* gameObjectDataPair);
    WorldObject* GetWorldObject(ObjectGuid guid);
    std::vector<Player*> GetPlayersInGroup();
    void DropQuest(uint32 questId);
    std::vector<const Quest*> GetAllCurrentQuests();
    std::vector<const Quest*> GetCurrentIncompleteQuests();
    std::set<uint32> GetAllCurrentQuestIds();
    std::set<uint32> GetCurrentIncompleteQuestIds();
    const Quest* GetCurrentIncompleteQuestWithId(uint32 questId);
    bool HasCurrentIncompleteQuestWithId(uint32 questId);
    std::vector<std::pair<const Quest*, uint32>> GetCurrentQuestsRequiringItemId(uint32 itemId);
    const AreaTableEntry* GetCurrentArea();
    const AreaTableEntry* GetCurrentZone();
    std::string GetLocalizedAreaName(const AreaTableEntry* entry);
    bool IsInCapitalCity();
    ChatChannelSource GetChatChannelSource(Player* bot, uint32 type, std::string channelName);
    bool SayToGuild(std::string msg, bool likePlayer = false);
    bool SayToWorld(std::string msg);
    bool SayToGeneral(std::string msg);
    bool SayToTrade(std::string msg);
    bool SayToLFG(std::string msg);
    bool SayToLocalDefense(std::string msg);
    bool SayToWorldDefense(std::string msg);
    bool SayToGuildRecruitment(std::string msg);
    bool SayToParty(std::string msg, bool likePlayer = false);
    bool SayToRaid(std::string msg);
    bool Yell(std::string msg, bool likePlayer = false);
    bool Say(std::string msg, bool likePlayer = false);
    bool Whisper(std::string msg, std::string receiverName, bool likePlayer = false);
    bool TellPlayer(Player* player, std::ostringstream &stream, PlayerbotSecurityLevel securityLevel = PlayerbotSecurityLevel::PLAYERBOT_SECURITY_ALLOW_ALL, bool isPrivate = true, bool ignoreSilent = false) { return TellPlayer(player, stream.str(), securityLevel, isPrivate, ignoreSilent); }
    bool TellPlayer(Player* player, std::string text, PlayerbotSecurityLevel securityLevel = PlayerbotSecurityLevel::PLAYERBOT_SECURITY_ALLOW_ALL, bool isPrivate = true, bool ignoreSilent = false);
    bool TellPlayerNoFacing(Player* player, std::ostringstream& stream, PlayerbotSecurityLevel securityLevel = PlayerbotSecurityLevel::PLAYERBOT_SECURITY_ALLOW_ALL, bool isPrivate = true, bool noRepeat = true, bool ignoreSilent = false) { return TellPlayerNoFacing(player, stream.str(), securityLevel, isPrivate, noRepeat, ignoreSilent); }
    bool TellPlayerNoFacing(Player* player, std::string text, PlayerbotSecurityLevel securityLevel = PlayerbotSecurityLevel::PLAYERBOT_SECURITY_ALLOW_ALL, bool isPrivate = true, bool noRepeat = true, bool ignoreSilent = false);
    bool TellDebug(Player* player, std::string text, std::string strategy = "debug", BotState state = BotState::BOT_STATE_NON_COMBAT){ if (HasStrategy(strategy, state)) return TellPlayerNoFacing(player, text, PlayerbotSecurityLevel::PLAYERBOT_SECURITY_ALLOW_ALL, true, false); return false;}
    bool TellError(Player* player, std::string text, PlayerbotSecurityLevel securityLevel = PlayerbotSecurityLevel::PLAYERBOT_SECURITY_ALLOW_ALL, bool ignoreSilent = false);
    void SpellInterrupted(uint32 spellid);
    int32 CalculateGlobalCooldown(uint32 spellid);
    void InterruptSpell(bool withMeleeAndAuto = true);
    bool RemoveAura(const std::string& name);
    void RemoveShapeshift();
    void WaitForSpellCast(Spell *spell);
    bool PlaySound(uint32 emote);
    bool PlayEmote(uint32 emote);
    bool PlayAttackEmote(float chanceDivider);
    void Ping(float x, float y);
    void Poi(float x, float y, std::string icon_name = "This way", Player* player = nullptr, uint32 flags = 99, uint32 icon = 6 /* red flag */, uint32 icon_data = 0);
    Item * FindPoison() const;
    Item * FindConsumable(uint32 displayId) const;
    Item * FindBandage() const;
    Item* FindStoneFor(Item* weapon) const;
    Item* FindOilFor(Item* weapon) const;
#ifdef MANGOSBOT_ZERO
    void ImbueItem(Item* item, uint16 targetFlag, ObjectGuid targetGUID);
#else
    void ImbueItem(Item* item, uint32 targetFlag, ObjectGuid targetGUID);
#endif
    void ImbueItem(Item* item, uint8 targetInventorySlot);
    void ImbueItem(Item* item, Unit* target);
    void ImbueItem(Item* item);
    void EnchantItemT(uint32 spellid, uint8 slot, Item* item = nullptr);
    uint32 GetBuffedCount(Player* player, std::string spellname);

    bool GetSpellRange(std::string name, float* maxRange, float* minRange = nullptr);
    uint32 GetSpellCastDuration(Spell* spell);

    virtual bool HasAura(std::string spellName, Unit* player, bool maxStack = false, bool checkIsOwner = false, int maxAmount = -1, bool hasMyAura = false, int minDuration = 0, int auraTypeId = TOTAL_AURAS);
    virtual bool HasAnyAuraOf(Unit* player, ...);
    virtual bool HasMyAura(std::string spellName, Unit* player) { return HasAura(spellName, player, false, false, -1, true); }
    uint8 GetHealthPercent(const Unit& target) const;
    uint8 GetHealthPercent() const;
    uint8 GetManaPercent(const Unit& target) const;
    uint8 GetManaPercent() const;

    virtual bool IsInterruptableSpellCasting(Unit* player, std::string spell);
    virtual bool HasAuraToDispel(Unit* player, uint32 dispelType);
    bool canDispel(const SpellEntry* entry, uint32 dispelType);
    static bool IsHealSpell(const SpellEntry* entry);

    static bool IsMiningNode(const GameObject* go);
    static bool IsHerb(const GameObject* go);

    bool HasSpell(std::string name) const;
    bool HasSpell(uint32 spellid) const;
    bool HasAura(uint32 spellId, Unit* player, bool checkOwner = false);
    Aura* GetAura(uint32 spellId, Unit* player, bool checkOwner = false);
    Aura* GetAura(std::string spellName, Unit* player, bool checkOwner = false);
    std::vector<Aura*> GetAuras(Unit* player, bool allAuras = true, bool positive = false);

    bool HasSpellItems(uint32 spellId, const Item* castItem) const;
    void DurabilityLoss(Item* item, double percent);

    virtual bool CanCastSpell(std::string name, Unit* target, uint8 effectMask, Item* itemTarget = nullptr, bool ignoreRange = false, bool ignoreInCombat = false, bool ignoreMount = false, SpellCastResult* checkResult = nullptr);
    bool CanCastSpell(uint32 spellid, Unit* target, uint8 effectMask, bool checkHasSpell = true, Item* itemTarget = nullptr, bool ignoreRange = false, bool ignoreInCombat = false, bool ignoreMount = false, SpellCastResult* checkResult = nullptr);
    bool CanCastSpell(uint32 spellid, GameObject* goTarget, uint8 effectMask, bool checkHasSpell = true, bool ignoreRange = false, bool ignoreInCombat = false, bool ignoreMount = false, SpellCastResult* checkResult = nullptr);
    bool CanCastSpell(uint32 spellid, float x, float y, float z, uint8 effectMask, bool checkHasSpell = true, Item* itemTarget = nullptr, bool ignoreRange = false, bool ignoreInCombat = false, bool ignoreMount = false, SpellCastResult* checkResult = nullptr);
    bool CanCastVehicleSpell(uint32 spellid, Unit* target);

    virtual bool CastSpell(std::string name, Unit* target, Item* itemTarget = nullptr, bool waitForSpell = true, uint32* outSpellDuration = nullptr);
    bool CastSpell(uint32 spellId, Unit* target, Item* itemTarget = nullptr, bool waitForSpell = true, uint32* outSpellDuration = nullptr);
    bool CastSpell(uint32 spellId, GameObject* goTarget, Item* itemTarget = nullptr, bool waitForSpell = true, uint32* outSpellDuration = nullptr);
    bool CastSpell(uint32 spellId, float x, float y, float z, Item* itemTarget = nullptr, bool waitForSpell = true, uint32* outSpellDuration = nullptr);
    bool CastPetSpell(uint32 spellId, Unit* target);
    bool CastVehicleSpell(uint32 spellId, Unit* target, float projectileSpeed, bool needTurn);
    bool CastVehicleSpell(uint32 spellId, float x, float y, float z);

    bool IsInVehicle(bool canControl = false, bool canCast = false, bool canAttack = false, bool canTurn = false, bool fixed = false, std::string vehicleName = "");

    uint32 GetEquipGearScore(Player* player, bool withBags, bool withBank);
    uint32 GetEquipStatsValue(Player* player);
    bool HasSkill(SkillType skill);
    bool IsAllowedCommand(std::string text);
    float GetRange(std::string type);

    static ReputationRank GetFactionReaction(FactionTemplateEntry const* thisTemplate, FactionTemplateEntry const* otherTemplate);
    static bool friendToAlliance(FactionTemplateEntry const* templateEntry) { return GetFactionReaction(templateEntry, sFactionTemplateStore.LookupEntry(1)) >= REP_NEUTRAL; }
    static bool friendToHorde(FactionTemplateEntry const* templateEntry) { return GetFactionReaction(templateEntry, sFactionTemplateStore.LookupEntry(2)) >= REP_NEUTRAL; }
    bool IsFriendlyTo(FactionTemplateEntry const* templateEntry) { return GetFactionReaction(bot->GetFactionTemplateEntry(), templateEntry) >= REP_NEUTRAL; }
    bool IsFriendlyTo(uint32 faction) { return GetFactionReaction(bot->GetFactionTemplateEntry(), sFactionTemplateStore.LookupEntry(faction)) >= REP_NEUTRAL; }
    static bool AddAura(Unit* unit, uint32 spellId);
    ReputationRank getReaction(FactionTemplateEntry const* factionTemplate) { return GetFactionReaction(bot->GetFactionTemplateEntry(), factionTemplate);}

    void InventoryIterateItems(IterateItemsVisitor* visitor, IterateItemsMask mask);
    void InventoryTellItems(Player* player, std::map<uint32, int> items, std::map<uint32, bool> soulbound);
    void InventoryTellItem(Player* player, ItemPrototype const* proto, int count, bool soulbound);
    std::list<Item*> InventoryParseItems(std::string text, IterateItemsMask mask);
    uint32 InventoryGetItemCount(FindItemVisitor* visitor, IterateItemsMask mask);
    std::string InventoryParseOutfitName(std::string outfit);
    ItemIds InventoryParseOutfitItems(std::string outfit);
    ItemIds InventoryFindOutfitItems(std::string name);

    void AccelerateRespawn(Creature* creature, float accelMod = 0);
    void AccelerateRespawn(ObjectGuid guid, float accelMod = 0) { Creature* creature = GetCreature(guid); if (creature) AccelerateRespawn(creature,accelMod); }

    std::list<Unit*> GetAllHostileUnitsAroundWO(WorldObject* wo, float distanceAround);
    std::list<Unit*> GetAllHostileNPCNonPetUnitsAroundWO(WorldObject* wo, float distanceAround);

    static void SendDelayedPacket(WorldSession* session, std::future<std::vector<std::pair<WorldPacket, uint32>>> futurePacket);
    void ReceiveDelayedPacket(std::future<std::vector<std::pair<WorldPacket, uint32>>> futurePacket);
 public:
    std::vector<Bag*> GetEquippedAnyBags();
    std::vector<Bag*> GetEquippedQuivers();
    std::vector<Item*> GetInventoryAndEquippedItems();
    std::vector<Item*> GetInventoryItems();
    uint32 GetInventoryItemsCountWithId(uint32 itemId);
    bool HasItemInInventory(uint32 itemId);
    bool HasNotFullStacksInBagsForLootItems(LootItemList &questLootItemList);
    bool HasQuestItemsInLootList(LootItemList &questLootItemList);
    bool HasQuestItemsInWOLootList(WorldObject* wo);
    bool CanLootSomethingFromWO(WorldObject* wo);
    PlayerbotHolder* GetHolder() const;
private:
    void InventoryIterateItemsInBags(IterateItemsVisitor* visitor);
    void InventoryIterateItemsInEquip(IterateItemsVisitor* visitor);   
    void InventoryIterateItemsInBank(IterateItemsVisitor* visitor);
    void InventoryIterateItemsInBuyBack(IterateItemsVisitor* visitor);

private:
    void _fillGearScoreData(Player *player, Item* item, std::vector<uint32>* gearScore, uint32& twoHandScore);
    bool IsTellAllowed(Player* player, PlayerbotSecurityLevel securityLevel = PlayerbotSecurityLevel::PLAYERBOT_SECURITY_ALLOW_ALL);

public:
	Player* GetBot() { return bot; }
    Player* GetMaster() { return master; }

    //Checks if the bot is really a player. Players always have themselves as master.
    bool IsRealPlayer() { return bot->GetSession()->GetRemoteAddress() != "disconnected/bot"; }
    bool IsRealPlayer(Unit* unit) { return unit->IsPlayer() && ((Player*)unit)->GetSession()->GetRemoteAddress() != "disconnected/bot"; }
    bool IsSelfMaster() { return master ? (master == bot) : false; }
    //Bot has a master that is a player.
    bool HasRealPlayerMaster() { return master && (!master->GetPlayerbotAI() || master->GetPlayerbotAI()->IsRealPlayer()); } 
    //Bot has a master that is actively playing.
    bool HasActivePlayerMaster() const { return master && !master->GetPlayerbotAI(); }
    //Checks if the bot is summoned as alt of a player
    bool IsAlt() { return HasRealPlayerMaster() && !sRandomPlayerbotMgr.IsRandomBot(bot); }
    //Get the group leader or the master of the bot.
    Player* GetGroupMaster() { return bot->InBattleGround() ? master : bot->GetGroup() ? (sObjectMgr.GetPlayer(bot->GetGroup()->GetLeaderGuid()) ? sObjectMgr.GetPlayer(bot->GetGroup()->GetLeaderGuid()) : master) : master; }

    bool IsGroupLeader() { return bot->GetGroup() && bot->GetGroup()->GetLeaderGuid() == bot->GetObjectGuid(); }

    //Check if player is safe to use.    
    static bool IsSafe(Player* player, WorldObject* obj) {return obj && obj->GetMapId() == player->GetMapId() && obj->GetInstanceId() == player->GetInstanceId() && (!obj->IsPlayer() || !((Player*)obj)->IsBeingTeleported() || !((Player*)obj)->GetSession()->GetPlayer()); }
    bool IsSafe(WorldObject* obj) { return IsSafe(bot, obj); }
    bool IsSafe(Player* player) { return IsSafe(bot, player); }

    //Returns a semi-random (cycling) number that is fixed for each bot.
    uint32 GetFixedBotNumber(BotTypeNumber typeNumber, uint32 maxNum = 100, float cyclePerMin = 1, bool ignoreGuid = false); 

    GrouperType GetGrouperType();
    GuilderType GetGuilderType();
    uint32 GetMaxPreferedGuildSize();

    bool HasPlayerNearby(WorldPosition pos, float range);
    bool HasPlayerNearby(float range = sPlayerbotAIConfig.reactDistance);
    bool HasManyPlayersNearby(uint32 trigerrValue = 20, float range = sPlayerbotAIConfig.sightDistance);
    bool ChannelHasRealPlayer(std::string channelName);


    ActivePiorityType GetPriorityType();
    std::pair<uint32,uint32> GetPriorityBracket(ActivePiorityType type);
    bool AllowActive(ActivityType activityType);
    bool AllowActivity(ActivityType activityType = ALL_ACTIVITY, bool checkNow = false);

    bool HasCheat(BotCheatMask mask) const;
    BotCheatMask GetCheat() { return cheatMask; }
    void SetCheat(BotCheatMask mask) { cheatMask = mask; }

    void SetMaster(Player* master) { this->master = master; }
    AiObjectContext* GetAiObjectContext() { return aiObjectContext; }
    void SetAiObjectContext(AiObjectContext* aiObjectContext) { this->aiObjectContext = aiObjectContext; }
    ChatHelper* GetChatHelper() { return &chatHelper; }
    bool IsOpposing(Player* player);
    static bool IsOpposing(uint8 race1, uint8 race2);
    PlayerbotSecurity* GetSecurity() { return &security; }

    WorldPosition GetJumpDestination() { return jumpDestination; }
    void SetJumpDestination(const WorldPosition& pos) { jumpDestination = pos; }
    void ResetJumpDestination() { jumpDestination = WorldPosition(); }

    void SetStuckDroppedTarget(ObjectGuid guid);
    bool IsStuckDroppedTarget(ObjectGuid guid) const;

    bool IsJumping() { return jumpTime; }
    void SetFallAfterJump() { fallAfterJump = true; }
    void SetJumpTime(uint32 time) { jumpTime = time; }
    bool CanMove();
    void StopMoving();
    bool IsInRealGuild();
    void SetPlayerFriend(bool isFriend) {isPlayerFriend = isFriend;}
    bool IsPlayerFriend() { return isPlayerFriend; }
    bool HasPlayerRelation();

    bool IsStateActive(BotState state) const;
    time_t GetCombatStartTime() const;

    void OnCombatStarted();
    void OnCombatEnded();
    void OnDeath();
    void OnResurrected();
    void LogKillEvents();
    uint32 GetProgressKills() const { return progressKills; }
    uint32 GetKillCount(uint32 window) const;
    bool IsStuckRearmed(const std::string& check) const;
    void MarkStuckRearmed(const std::string& check);
    
    void SetActionDuration(const Action* action);
    void SetActionDuration(uint32 duration);

    const Action* GetLastExecutedAction(BotState state) const;
    std::string GetLastAction(BotState state);
    std::string GetLastExecutedActionName(BotState state);
    std::string GetLastActionDecision(BotState state);

    bool IsImmuneToSpell(uint32 spellId) const;

    bool IsInPve();
    bool IsInPvp();
    bool IsInRaid();

    void SetMoveToTransport(bool flag = true) { isMovingToTransport = flag; }
    bool GetMoveToTransport() { return isMovingToTransport; }

    void SetShouldLogOut(bool val = true) { shouldLogOut = val; }
    bool GetShouldLogOut() { return shouldLogOut; }

    PlayerTalentSpec GetTalentSpec();
    void UpdateTalentSpec(PlayerTalentSpec spec = PlayerTalentSpec::TALENT_SPEC_INVALID);

    bool CanEnterArea(const AreaTrigger* area);
    void Unmount();

    // Hands a packet to the bot's session as a client would send it. The world
    // thread handles a PROCESS_THREADUNSAFE opcode at its next session update,
    // when no map is updating; the bot AI itself runs in the thread of its map.
    // A PROCESS_MAP_THREAD opcode is never handled: a bot session has no socket.
    void QueuePacket(WorldPacket& pkt);

    float GetLevelFloat() const;

    static bool CanSpellClick(Player* bot, uint32 entry);
    bool CanSpellClick(ObjectGuid guid) const;
    bool HandleSpellClick(uint32 entry);
    bool HandleSpellClick(ObjectGuid guid);

    void SetLastEvent(Event& event) { lastEvent = event; }
    Event& GetLastEvent() { return lastEvent; }

#ifdef BUILD_ELUNA
    MaNGOS::unique_weak_ptr<PlayerbotAI> GetWeakPtr() const { return m_weakRef; }
    void SetWeakPtr(MaNGOS::unique_weak_ptr<PlayerbotAI> weakRef) { m_weakRef = std::move(weakRef); }
#endif

private:
    bool UpdateAIReaction(uint32 elapsed, bool minimal, bool isStunned);
    void UpdateFaceTarget(uint32 elapsed, bool minimal);
    bool TryMountWithGroupMaster(Group const& group);
    bool CountProgressKill(ObjectGuid guid);
    void UpdateFollowDelay();
    void ResetFollowDelay();
    void DisarmFollowDelay();
    void SetFollowDelayBlock(bool block);
    bool CanDelayFollow(Unit* followTarget);

protected:
	Player* bot;
	Player* master;
	uint32 accountId;
    ObjectGuid m_killWatchTarget;
    ObjectGuid stuckDroppedTarget;
    uint32 stuckDroppedTime = 0;
    uint32 progressKills = 0;
    std::map<uint32, time_t> progressKillRegistry;
    std::map<std::string, time_t> stuckRearm;
    std::deque<time_t> killTimes;
    AiObjectContext* aiObjectContext;
    Engine* currentEngine;
    ReactionEngine* reactionEngine;
    Engine* engines[(uint8)BotState::BOT_STATE_ALL];
    BotState currentState;

    std::deque<ActionHistoryEntry> actionHistory;
    std::vector<std::string> savedCombatOrders;
    uint8 savedCombatOrderDelay = 0;
    std::string savedCombatOrderTarget;
    std::string savedResistOrder;
    bool hasSavedCombatOrders = false;
    uint32 actionHistorySize = 0;
    uint32 aiTick = 0;
    ChatHelper chatHelper;
    std::queue<ChatCommandHolder> chatCommands;
    std::queue<ChatQueuedReply> chatReplies;
    std::mutex chatRepliesMutex;
    PacketHandlingHelper botOutgoingPacketHandlers;
    PacketHandlingHelper masterIncomingPacketHandlers;
    PacketHandlingHelper masterOutgoingPacketHandlers;
    CompositeChatFilter chatFilter;
    PlayerbotSecurity security;
    std::map<std::string, time_t> whispers;
    std::pair<ChatMsg, time_t> currentChat;
    static std::set<std::string> unsecuredCommands;
    bool allowActive[MAX_ACTIVITY_TYPE];
    time_t allowActiveCheckTimer[MAX_ACTIVITY_TYPE];
    bool inCombat = false;
    bool isMoving = false;
    bool isWaiting = false;
    bool followDelayArmed = false;
    bool followDelayBotWasMoving = false;
    uint32 followDelayUntil = 0;
    ObjectGuid followDelayTarget;
    BotCheatMask cheatMask = BotCheatMask::none;
    WorldPosition jumpDestination;
    uint32 jumpTime;
    bool fallAfterJump;
    uint32 faceTargetUpdateDelay;
    time_t lastTickResetStrategies = 0;
    bool tickResetStrategiesPending = false;
    bool isPlayerFriend = false;
    bool isMovingToTransport = false;
    bool shouldLogOut = false;
    bool m_recordMessages = false;
    bool m_recordIncommingMessages = false;
    std::vector<std::string> m_recordedMessages;
    Event lastEvent;

public:
    void RecordMessages(bool record, bool incomming = false) { m_recordMessages = record; m_recordIncommingMessages = incomming; if (!record) m_recordedMessages.clear(); }
    bool IsRecordingMessages() const { return m_recordMessages; }
    bool IsRecordingIncommingMessages() const { return m_recordIncommingMessages; }
    std::vector<std::string> GetRecordedMessages() { m_recordMessages = false; m_recordIncommingMessages= false; auto msgs = m_recordedMessages; m_recordedMessages.clear(); return msgs; }
    void ClearRecordedMessages() { m_recordedMessages.clear(); m_recordMessages = false; m_recordIncommingMessages = false;}

#ifdef BUILD_ELUNA
    MaNGOS::unique_weak_ptr<PlayerbotAI> m_weakRef;
#endif
};

template<typename T>
T* PlayerbotAI::GetStrategy(const std::string& name, BotState type)
{
    return  dynamic_cast<T*>(engines[(uint8)type]->GetStrategy(name));
}
