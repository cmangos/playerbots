#!/usr/bin/env python3
"""Compile actual runtime/static GUID lookup functions with minimal map stubs."""
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
def function(text,signature):
    start=text.index(signature);brace=text.index('{',start);depth=1;end=brace+1
    while depth:
        depth+=(text[end]=='{')-(text[end]=='}');end+=1
    return text[start:end]

prefix=r'''
#include <cassert>
#include <cstdint>
#include <map>
#include <utility>
#include <iostream>
using uint32=uint32_t;
enum HighGuid {HIGHGUID_PLAYER,HIGHGUID_GAMEOBJECT,HIGHGUID_UNIT,HIGHGUID_VEHICLE,
 HIGHGUID_TRANSPORT,HIGHGUID_MO_TRANSPORT,HIGHGUID_ITEM,HIGHGUID_PET,HIGHGUID_DYNAMICOBJECT,HIGHGUID_CORPSE};
struct ObjectGuid {
 HighGuid high=HIGHGUID_GAMEOBJECT;uint32 entry=0,counter=0;
 HighGuid GetHigh()const{return high;} uint32 GetEntry()const{return entry;}uint32 GetCounter()const{return counter;}
};
struct WorldObject {uint32 map=0;float x=0,y=0,z=0;uint32 entry=0;};
struct GameObject:WorldObject {uint32 GetEntry()const{return entry;}};
struct Creature:WorldObject{};struct Player:WorldObject{};
struct Spawn {uint32 id=0;float x=0,y=0,z=0;};
using GameObjectDataPair=std::pair<uint32,Spawn>;using CreatureDataPair=GameObjectDataPair;
struct Map {
 std::map<uint32,GameObject*> runtime,spawns;
 GameObject* GetGameObject(ObjectGuid g){auto it=runtime.find(g.counter);return it!=runtime.end()&&it->second->entry==g.entry?it->second:nullptr;}
 GameObject* GetGameObject(uint32 db){auto it=spawns.find(db);return it==spawns.end()?nullptr:it->second;}
 Creature* GetAnyTypeCreature(ObjectGuid){return nullptr;}
};
Map testMap;
struct MapMgr {Map* FindMap(uint32 map,uint32 instance){return map==0&&instance==7?&testMap:nullptr;}} sMapMgr;
struct Accessor {Player* FindPlayer(ObjectGuid){return nullptr;}} sObjectAccessor;
struct ObjectMgr {
 std::map<uint32,GameObjectDataPair> objects;
 GameObjectDataPair const* GetGODataPair(uint32 id){auto it=objects.find(id);return it==objects.end()?nullptr:&it->second;}
 CreatureDataPair const* GetCreatureDataPair(uint32){return nullptr;}
} sObjectMgr;
namespace ai {
struct WorldPosition {
 uint32 mapid=0;float x=0,y=0,z=0;
 void set(WorldPosition const& p){*this=p;}
 void set(WorldObject const* p){mapid=p->map;x=p->x;y=p->y;z=p->z;}
 void set(GameObjectDataPair const* p){x=p->second.x;y=p->second.y;z=p->second.z;}
 void setMapId(uint32 m){mapid=m;}void setX(float v){x=v;}
 Map* getMap(uint32 instance)const{return sMapMgr.FindMap(mapid,instance);}
 void set(ObjectGuid const&,uint32,uint32);
};
struct GuidPosition:ObjectGuid,WorldPosition {
 explicit operator bool()const{return counter!=0;}
 GameObject* GetGameObject(uint32)const;
};
}
using namespace ai;
'''
body=function((ROOT/'WorldPosition.cpp').read_text(),'void WorldPosition::set(const ObjectGuid&')
body+='\n'+function((ROOT/'GuidPosition.cpp').read_text(),'GameObject* GuidPosition::GetGameObject')
header=(ROOT/'GuidPosition.h').read_text()
assert 'if (IsGameObject()) return GetGameObject(m_instanceId);' in header
tests=r'''
int main(){
 GameObject live;live.map=0;live.x=-485;live.y=-1344;live.z=53;live.entry=100;
 testMap.runtime[777]=&live;testMap.spawns[17]=&live;
 sObjectMgr.objects[17]={17,{100,-480,-1340,50}};
 ObjectGuid runtime{HIGHGUID_GAMEOBJECT,100,777};
 WorldPosition a;a.set(runtime,0,7);assert(a.x==-485&&a.y==-1344&&a.z==53);
 ObjectGuid database{HIGHGUID_GAMEOBJECT,100,17};
 WorldPosition b;b.set(database,0,7);assert(b.x==-480);
 // Matching runtime identity wins over an unrelated database counter collision.
 sObjectMgr.objects[777]={777,{999,42,43,44}};
 WorldPosition c;c.set(runtime,0,7);assert(c.x==-485);
 // Unknown runtime GUIDs must not inherit another template's spawn position.
 ObjectGuid stale{HIGHGUID_GAMEOBJECT,100,888};
 sObjectMgr.objects[888]={888,{999,42,43,44}};
 WorldPosition d;d.set(stale,0,7);assert(d.x==0&&d.y==0&&d.z==0);
 GuidPosition rp;static_cast<ObjectGuid&>(rp)=runtime;
 assert(rp.GetGameObject(7)==&live);
 GuidPosition dp;static_cast<ObjectGuid&>(dp)=database;
 assert(dp.GetGameObject(7)==&live);
 assert(dp.GetGameObject(8)==nullptr);
 GameObject wrong;wrong.entry=999;testMap.spawns[888]=&wrong;
 GuidPosition sp;static_cast<ObjectGuid&>(sp)=stale;
 assert(sp.GetGameObject(7)==nullptr);
 // Preserve entry-less static lookup compatibility.
 GuidPosition noentry;static_cast<ObjectGuid&>(noentry)=ObjectGuid{HIGHGUID_GAMEOBJECT,0,17};
 assert(noentry.GetGameObject(7)==&live);
 testMap.runtime.clear();WorldPosition unloaded;unloaded.set(database,0,8);assert(unloaded.x==-480);
 std::cout<<"Runtime/static GO lookup scenarios PASS\n";
}
'''
with tempfile.TemporaryDirectory(prefix='guid-lookup-tests-') as tmp:
    source=Path(tmp)/'tests.cpp';binary=Path(tmp)/'tests'
    source.write_text(prefix+body+tests)
    subprocess.run(['c++','-std=c++17','-DMANGOSBOT_TWO','-Wall','-Wextra','-Werror','-Wno-unused-parameter',str(source),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
