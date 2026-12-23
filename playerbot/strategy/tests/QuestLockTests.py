#!/usr/bin/env python3
"""Execute production lock selection and quest dependency functions with core stubs.

No database, game connection, item grants or quest completion is involved.
The production functions are compiled verbatim, not reimplemented in this test.
"""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def function(text, signature):
    start = text.index(signature)
    brace = text.index('{', start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (text[end] == '{') - (text[end] == '}')
        end += 1
    return text[start:end]


quest = (ROOT / 'strategy/values/QuestValues.cpp').read_text()
loot = (ROOT / 'strategy/actions/LootAction.cpp').read_text()
opening = function(loot, 'bool OpenLootAction::DoLoot')
assert opening.index('!lootObject.IsLootPossible(bot)', opening.index('GameObject* go')) < opening.index('chat->formatQItem')
assert opening.index('chat->formatQItem') < opening.index('GetOpeningSpell(lootObject)')
generic_use=function((ROOT/'strategy/actions/UseItemAction.cpp').read_text(), 'bool UseAction::UseGameObject')
assert generic_use.index('HasItemKeyAlternative') < generic_use.index('CMSG_GAMEOBJ_USE')
assert generic_use.index('!loot.IsLootPossible(bot)') < generic_use.index('DoSpecificAction("open loot", event, true)')
rpg = (ROOT / 'strategy/actions/RpgSubActions.h').read_text()
assert 'SET_AI_VALUE(LootObject, "loot target", loot)' in rpg
assert 'DoSpecificAction("open loot", ActionEvent(event), true)' in rpg
travel = (ROOT / 'TravelMgr.cpp').read_text()
assert 'IsNeeded(ai, GetQuestId(), GetObjective(), GetEntry())' in travel
assert 'IsNeeded(ai, questId, objective, entry.first)' in quest

prefix = r'''
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <list>
#include <map>
#include <set>
#include <unordered_set>
#include <vector>
#include "LockAlternative.h"
using uint32 = uint32_t;
using int32 = int32_t;
constexpr uint32 QUEST_OBJECTIVES_COUNT=4, QUEST_SOURCE_ITEM_IDS_COUNT=4, MAX_LOCK_CASE=8;
constexpr uint32 LOCK_KEY_ITEM=1, LOCK_KEY_SKILL=2, QUEST_STATUS_INCOMPLETE=3;
enum SkillType {SKILL_NONE=0, SKILL_MINING=186, SKILL_SKINNING=393, SKILL_FISHING=356, PICK=633};
enum LockType {PICK_LOCK=1};
SkillType SkillByLockType(LockType t) {return int(t)==1 ? PICK : SKILL_NONE;}
struct LockEntry {uint32 Type[8]{}, Index[8]{}, Skill[8]{};};
struct GameObjectInfo {uint32 lock=1; uint32 GetLockId() const{return lock;}};
struct Quest {
 int32 ReqCreatureOrGOId[4]{}; uint32 ReqCreatureOrGOCount[4]{};
 uint32 ReqSourceId[4]{}, ReqItemId[4]{}, ReqItemCount[4]{};
 bool active=true; bool IsActive() const{return active;}
};
struct QuestStatusData {uint32 m_status=3, m_creatureOrGOcount[4]{}, m_itemcount[4]{};};
struct Player {
 bool active=true; std::set<uint32> items, eligible; std::map<uint32,uint32> skills;
 std::map<uint32,QuestStatusData> status{{1,{}}};
 bool HasItemCount(uint32 id, uint32, bool=false){return items.count(id);}
 uint32 GetSkillValue(uint32 id){return skills[id];}
 bool HasQuestForItem(uint32 id){return eligible.count(id);}
 bool IsActiveQuest(uint32){return active;}
 auto& getQuestStatusMap(){return status;}
};
enum BotCheatMask {item};
constexpr uint32 ITEM_CLASS_KEY=13, ITEM_CLASS_QUEST=12, ITEM_CLASS_GEM=3, INVTYPE_NON_EQUIP=0;
struct ItemPrototype {uint32 Class=0, InventoryType=0, ItemId=200, StartQuest=0;};
struct PlayerbotAI {Player* bot; bool cheats=false; Player* GetBot(){return bot;} bool HasCheat(BotCheatMask){return cheats;}};
Quest q; GameObjectInfo go, go2{2}; LockEntry lockRecord, lockRecord2;
struct ObjectManager {
 GameObjectInfo const* GetGameObjectInfo(uint32 id){return id==100 ? &go : id==101 ? &go2 : nullptr;}
 Quest const* GetQuestTemplate(uint32 id){return id==1 ? &q : nullptr;}
} sObjectMgr;
struct LockStore {LockEntry const* LookupEntry(uint32 id){return id==1 ? &lockRecord : id==2 ? &lockRecord2 : nullptr;}} sLockStore;
std::map<uint32,std::list<int32>> drops;
#define GAI_VALUE2(type,name,id) ::drops[id]
namespace ai {
struct NeedQuestObjectiveValue {
 static std::vector<uint32> GetObjectiveKeys(Quest const*,uint32);
 static bool CanOpenObjective(Player*,Quest const*,uint32);
 static bool IsNeeded(PlayerbotAI*,uint32,uint32,int32);
};
}
using namespace ai;
'''
body = '\n'.join(function(quest, signature) for signature in [
    'std::vector<uint32> NeedQuestObjectiveValue::GetObjectiveKeys',
    'bool NeedQuestObjectiveValue::CanOpenObjective',
    'bool NeedQuestObjectiveValue::IsNeeded'])
body += '\n'+function((ROOT/'strategy/actions/UseItemAction.cpp').read_text(), 'bool RequiresItemToUse')
tests = r'''
int main() {
 Player p; PlayerbotAI a{&p}; p.eligible={200,201};
 ItemPrototype key;key.Class=ITEM_CLASS_KEY;
 assert(RequiresItemToUse(&key,&a,&p));
 a.cheats=true;
 assert(RequiresItemToUse(&key,&a,&p));
 ItemPrototype consumable;
 assert(!RequiresItemToUse(&consumable,&a,&p));
 a.cheats=false;
 assert(RequiresItemToUse(&consumable,&a,&p));
 q.ReqCreatureOrGOId[0]=-100; q.ReqCreatureOrGOCount[0]=1;
 q.ReqCreatureOrGOId[1]=-101; q.ReqCreatureOrGOCount[1]=1;
 // Deliberately do not align ReqSource indexes with objective indexes.
 q.ReqSourceId[3]=200; q.ReqSourceId[2]=201;
 lockRecord.Type[0]=LOCK_KEY_ITEM; lockRecord.Index[0]=200;
 lockRecord.Type[1]=LOCK_KEY_SKILL; lockRecord.Index[1]=1; lockRecord.Skill[1]=100;
 lockRecord2=lockRecord;lockRecord2.Index[0]=201;
 drops[200]={300}; drops[201]={301};
 assert(NeedQuestObjectiveValue::GetObjectiveKeys(&q,0)==std::vector<uint32>{200});
 assert(NeedQuestObjectiveValue::GetObjectiveKeys(&q,1)==std::vector<uint32>{201});
 assert(NeedQuestObjectiveValue::GetObjectiveKeys(&q,4).empty());
 assert(NeedQuestObjectiveValue::GetObjectiveKeys(nullptr,0).empty());
 assert(!NeedQuestObjectiveValue::CanOpenObjective(&p,&q,0));
 assert(!NeedQuestObjectiveValue::IsNeeded(&a,1,0,-100));
 assert(NeedQuestObjectiveValue::IsNeeded(&a,1,0,300));
 assert(!NeedQuestObjectiveValue::IsNeeded(&a,1,0,301));
 p.items={201}; // Wrong key must not satisfy this lock.
 assert(!NeedQuestObjectiveValue::CanOpenObjective(&p,&q,0));
 p.items={200};
 assert(NeedQuestObjectiveValue::CanOpenObjective(&p,&q,0));
 assert(NeedQuestObjectiveValue::IsNeeded(&a,1,0,-100));
 assert(!NeedQuestObjectiveValue::IsNeeded(&a,1,0,300));
 assert(SelectLockAlternative(lockRecord,1,2,[&](uint32 k){return p.items.count(k);},[](uint32,uint32){return false;})==0);
 p.items.clear(); p.skills[PICK]=99;
 assert(!NeedQuestObjectiveValue::CanOpenObjective(&p,&q,0));
 p.skills[PICK]=100;
 assert(NeedQuestObjectiveValue::CanOpenObjective(&p,&q,0));
 assert(!NeedQuestObjectiveValue::IsNeeded(&a,1,0,300));
 assert(NeedQuestObjectiveValue::IsNeeded(&a,1,0,-100));
 p.items={200};
 assert(SelectLockAlternative(lockRecord,1,2,[&](uint32 k){return p.items.count(k);},[](uint32,uint32){return true;})==0);
 // Completed objective: neither its lock nor its jailor remains a target.
 p.status[1].m_creatureOrGOcount[0]=1;
 assert(!NeedQuestObjectiveValue::IsNeeded(&a,1,0,-100));
 assert(!NeedQuestObjectiveValue::IsNeeded(&a,1,0,300));
 assert(NeedQuestObjectiveValue::IsNeeded(&a,1,1,-101));
 p.skills.clear();
 assert(!NeedQuestObjectiveValue::IsNeeded(&a,1,1,-101));
 assert(NeedQuestObjectiveValue::IsNeeded(&a,1,1,301));
 p.items={201};
 assert(NeedQuestObjectiveValue::IsNeeded(&a,1,1,-101));
 assert(!NeedQuestObjectiveValue::IsNeeded(&a,1,1,301));
 p.status[1].m_status=1;
 assert(!NeedQuestObjectiveValue::IsNeeded(&a,1,1,-101));
 p.status[1].m_status=3; p.active=false;
 assert(!NeedQuestObjectiveValue::IsNeeded(&a,1,1,-101));
 p.active=true; p.items.clear();p.skills.clear();p.eligible.clear();
 p.status[1].m_creatureOrGOcount[0]=0;
 assert(!NeedQuestObjectiveValue::IsNeeded(&a,1,0,300));
 p.eligible={200};
 assert(NeedQuestObjectiveValue::IsNeeded(&a,1,0,300));
 // Unrelated source item must not become an acquisition target.
 q.ReqSourceId[3]=999;
 assert(NeedQuestObjectiveValue::GetObjectiveKeys(&q,0).empty());
 assert(NeedQuestObjectiveValue::IsNeeded(&a,1,0,-100));
 LockEntry empty;
 assert(!HasItemKeyAlternative(empty,1));
 assert(HasItemKeyAlternative(lockRecord,1));
 LockEntry emptyIndex;emptyIndex.Type[0]=1;
 assert(!HasItemKeyAlternative(emptyIndex,1));
 assert(SelectLockAlternative(empty,1,2,[](uint32){return true;},[](uint32,uint32){return false;})==-1);
 LockEntry multiple;multiple.Type[0]=1;multiple.Index[0]=400;multiple.Type[7]=1;multiple.Index[7]=401;
 assert(SelectLockAlternative(multiple,1,2,[](uint32 k){return k==401;},[](uint32,uint32){return false;})==7);
 assert(SelectLockAlternative(multiple,1,2,[](uint32){return false;},[](uint32,uint32){return false;})==-1);
 std::cout << "Quest lock component scenarios PASS\n";
}
'''
with tempfile.TemporaryDirectory(prefix='quest-lock-tests-') as tmp:
    source = Path(tmp) / 'tests.cpp'
    executable = Path(tmp) / 'tests'
    source.write_text(prefix + body + tests)
    subprocess.run(['c++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-Wno-unused-parameter', '-I'+str(ROOT),
                    str(source), '-o', str(executable)], check=True)
    subprocess.run([str(executable)], check=True)
print('Quest lock routing integration checks PASS')
