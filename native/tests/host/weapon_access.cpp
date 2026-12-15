#include "weapon_access.h"
#include <cassert>
#include <cstdio>
#include <string>
static bool ready=false,held=false;
static unsigned calls=0,clears=0;
static double initial=1,current=1;
static int info(HfLuaInfo* s){
    assert(s->size==sizeof *s);s->bridge=3;s->sdk=20;s->ready=ready?2:0;s->build="25480438";return 1;
}
static HfMod* acquire(const char* id){
    assert(std::string(id)=="hfe.weapon-options");return reinterpret_cast<HfMod*>(&calls);
}
static int get(HfMod*,const char* component,uint64_t ref,uint32_t off,uint32_t type,HfLuaValue* v){
    assert(ref==123);
    if(off==4)assert(std::string(component)=="LoadoutEntryComponentData"&&type==HF_TYPE_U32);
    else assert(off==196&&type==HF_TYPE_U8&&std::string(component)=="EquipmentComponentData");
    v->type=type;v->now=current;v->base=held?current:initial;v->holder=held?"lua.hfe.weapon-options":nullptr;return 1;
}
static int set(HfMod*,const char*,uint64_t,uint32_t,uint32_t,double n,uint64_t,uint32_t flags){
    assert(!flags);++calls;current=n;held=true;return 1;
}
static int clear(HfMod*,const char*,uint64_t,uint32_t,uint32_t){
    ++clears;current=initial;held=false;return 1;
}
int main(){
    weapon_access::Bridge b;
    HfLiveValue v{};const char* why=nullptr;
    auto access=[&](bool armory,const double* change=nullptr,bool reset=false){return b.access(armory,123,initial,v,change,reset,why);};
    assert(!access(true)&&why);
    b={info,acquire,get,set,clear};
    assert(!access(true)&&!b.handle);
    ready=true;
    double secondary=3,invalid=2,primary=1;
    assert(access(true)&&!why&&v.now.number==1);
    assert(!access(true,&invalid)&&!calls);
    assert(access(true,&secondary)&&access(true)&&v.now.number==3&&v.base.number==1);
    assert(access(true,&primary)&&access(true,nullptr,true)&&!held);
    initial=current=0;
    assert(access(false)&&v.now.number==0&&!access(false,&invalid));
    assert(access(false,&primary)&&access(false)&&v.now.number==1);
    assert(access(false,nullptr,true)&&current==0&&calls==3&&clears==2);
    puts("Equipment bridge readiness, typed readback, choices and reset passed.");
}
