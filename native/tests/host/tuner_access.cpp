#include "grip_access.h"
#include "spawn_weight.h"
#include <cassert>
#include <cstdio>
#include <cstring>

static HfEquipment equipment{};
static uint32_t bytes=sizeof equipment,role=HF_SESSION_SOLO;
static bool available=true,failWrite=false;
static int writes=0;
static bool aliasRecord=false;
static void* typeRecord(uint64_t id){
    return id==7||aliasRecord?&equipment:nullptr;
}
int main(){
    HfApi api{};
    api.session=[](HfMod*,HfSession* state){state->role=role;};
    api.component_record=[](const char* c,uint64_t id,uint32_t* stride)->uintptr_t{
        assert(!strcmp(c,"EquipmentComponentData")&&id==7);
        *stride=bytes;return available?reinterpret_cast<uintptr_t>(&equipment):0;
    };
    api.read=[](uintptr_t p,void* dest,size_t size){
        assert(p==reinterpret_cast<uintptr_t>(&equipment.one_handed)&&size==1);
        memcpy(dest,&equipment.one_handed,1);return 0;
    };
    api.write=[](uintptr_t p,const void* src,size_t size){
        assert(p==reinterpret_cast<uintptr_t>(&equipment.one_handed)&&size==1);
        if(failWrite)return 1;
        memcpy(&equipment.one_handed,src,1);++writes;return 0;
    };
    grip_access::Records records;HfLiveValue sample{};
    double on=1,off=0,invalid=.5;
    auto access=[&](const double* v,bool reset=false){return records.access(&api,nullptr,7,sample,v,reset);};
    available=false;assert(!access(&on));available=true;
    bytes=231;assert(!access(&on));bytes=232;
    role=HF_SESSION_JOINER;assert(!access(&on));role=HF_SESSION_SOLO;
    equipment.one_handed=2;assert(!access(&on));equipment.one_handed=0;
    assert(!access(&invalid)&&writes==0);
    failWrite=true;assert(!access(&on)&&records.held.empty());failWrite=false;
    assert(access(&on)&&equipment.one_handed==1&&sample.base.number==0);
    assert(access(nullptr)&&sample.now.number==1&&sample.now.type==HF_TYPE_U8);
    assert(access(&off)&&equipment.one_handed==0);
    assert(access(&on)&&access(nullptr,true)&&equipment.one_handed==0&&records.held.empty());
    equipment.one_handed=1;
    assert(access(&off)&&sample.base.number==1);
    records.release(&api,nullptr);assert(equipment.one_handed==1&&records.held.empty());
    assert(access(&off));equipment.one_handed=1;
    int before=writes;records.release(&api,nullptr);
    assert(writes==before&&records.held.empty());
    // Ship with an omitted component in the plan. No held weapon or avatar.
    available=false;api.size=sizeof api;
    const HfApi* table=&api;
    auto mod=reinterpret_cast<HfMod*>(&table);
    api.game_state=[](HfMod*)->uint32_t{return HF_STATE_SHIP;};
    api.function=[](HfMod*,const char* name)->uintptr_t{
        assert(!strcmp(name,"EquipmentTypeRecord"));
        return reinterpret_cast<uintptr_t>(&typeRecord);
    };
    auto ship=[&](const double* value,bool reset=false){return records.access(&api,mod,7,sample,value,reset);};
    equipment.one_handed=0;
    assert(ship(&on)&&equipment.one_handed==1&&sample.base.number==0);
    assert(ship(&off)&&equipment.one_handed==0);
    assert(ship(&on)&&ship(nullptr,true)&&equipment.one_handed==0);
    aliasRecord=true;assert(!ship(&on)&&equipment.one_handed==0);
    aliasRecord=false;role=HF_SESSION_JOINER;assert(!ship(&on)&&equipment.one_handed==0);
    for(const char* c:{"EnemyRoster","EnemyRosterLevel11"}){
        assert(spawn_weight::defer(c,false,0)&&!spawn_weight::defer(c,true,0)&&!spawn_weight::defer(c,false,1));
    }
    assert(!spawn_weight::defer("EnemyComposition",false,0));
    const char* tag="live edit of 0000000000000007 EnemyRoster.weights (line 0) not applied: its enemy's last spawn weight at this level on planets";
    assert(spawn_weight::protectedZero(tag,"EnemyRoster",7));
    assert(!spawn_weight::protectedZero(tag,"EnemyRoster",8));
    assert(!spawn_weight::protectedZero(tag,"EnemyRosterLevel11",7));
    puts("Grip fallback, reset, ownership and spawn-weight ordering checks passed.");
}
