#include <cmath>
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <vector>
#include "../../src/json.h"

static unsigned char manager[0x1000]{}, kits[2][64]{};
static uintptr_t kitList[]={(uintptr_t)kits[0],(uintptr_t)kits[1]};
static uint64_t now;
static void* owner;
struct HfPassives{unsigned players=1,kit_armor=2,armor=2,want_armor=0xffffffffu,want_second=0xffffffffu;};
static HfPassives state;
static unsigned requests=0;
struct Api{
    bool get_passives(void*,HfPassives* out){*out=state;return true;}
    int set_passives(void*,unsigned a,unsigned b){++requests;state.want_armor=a;state.want_second=b;return 1;}
    int write_u32_if(void*,uintptr_t at,uint32_t expected,uint32_t desired){
        uint32_t actual;memcpy(&actual,(void*)at,4);
        if(actual!=expected&&actual!=desired)return 1;
        memcpy((void*)at,&desired,4);return 0;
    }
};
static Api mock,*api=&mock;
static void* hf_global_CustomizationManager(void*){return manager;}
static uint64_t GetTickCount64(){return now;}
template<class T> static bool read(uintptr_t at,T& v){if(!at)return false;memcpy(&v,(void*)at,sizeof v);return true;}
template<class T> static void put(void* at,T value){memcpy(at,&value,sizeof value);}
#include "../../src/armor.inc"

int main(){
    put(manager,(uintptr_t)kitList);put(manager+8,2u);put(manager+0x8e8,1u);
    for(int i=0;i<2;i++){put(kits[i],100u+i);put(kits[i]+16,kitNames[i].id);put(kits[i]+28,2u);}
    hfjson::Value config;
    auto& a=config.At(kitNames[0].name);a.At("extended.armor.stack_count")=hfjson::Value::MakeNumber(5,true);
    a.At("extended.armor.slot_1")=hfjson::Value::MakeNumber(11,true);
    loadArmor(&config);put(manager+0x978,100u);applyArmor(true);
    assert(verifiedArmorName(true)==kitNames[0].id);
    assert(kitBase.at(kitNames[1].name)==2);
    put(manager+0x978,101u);
    assert(verifiedArmorName(true)==0); // stale carrier must never leak old profile
    now+=1001;applyArmor(true);
    assert(verifiedArmorName(true)==kitNames[1].id);
    put(manager+0x8e8,2u);assert(verifiedArmorName(true)==0);
    now+=1001;applyArmor(true);assert(verifiedArmorName(true)==0);
    put(manager+0x8e8,1u);now+=1001;applyArmor(true);
    assert(verifiedArmorName(true)==kitNames[1].id);
    applyArmor(false);assert(verifiedArmorName(false)==0);
    loadArmor(nullptr);now+=1001;applyArmor(true);assert(verifiedArmorName(true)==kitNames[1].id);
    // No weight-body geometry is needed for the independent passive field.
    hfjson::Value change;change.kind=hfjson::Value::Object;
    change.At(kitNames[1].name).At("extended.armor.passive")=hfjson::Value::MakeNumber(38,true);
    // At() requires explicit object kind for newly nested values.
    auto& entry=change.At(kitNames[1].name);entry.kind=hfjson::Value::Object;
    entry.At("extended.armor.passive")=hfjson::Value::MakeNumber(38,true);
    loadArmor(&change);now+=1001;applyArmor(true);
    uint32_t value;memcpy(&value,kits[1]+28,4);
    assert(value==2&&state.want_armor==38&&armorSyncStatus==1);
    state.armor=38;now+=1001;applyArmor(true);
    memcpy(&value,kits[1]+28,4);assert(value==38&&state.want_armor==0xffffffffu&&armorSyncStatus==2);
    state.kit_armor=38;
    loadArmor(nullptr);now+=1001;applyArmor(true);
    assert(state.want_armor==2);
    state.armor=2;now+=1001;applyArmor(true);
    memcpy(&value,kits[1]+28,4);assert(value==2&&state.want_armor==0xffffffffu);
    state.kit_armor=2;state.want_second=7;
    loadArmor(&change);now+=1001;applyArmor(true);
    assert(state.want_armor==38);
    loadArmor(nullptr);now+=1001;applyArmor(true);
    assert(state.want_armor==0xffffffffu&&state.want_second==7);
    // Do not steal an existing explicit slot request.
    loadArmor(&change);state.want_armor=6;state.armor=6;now+=1001;applyArmor(true);
    memcpy(&value,kits[1]+28,4);assert(value==2&&state.want_armor==6&&armorSyncStatus==4);
    // Restoring an original package must not request a foreign package.
    state.want_armor=0xffffffffu;state.armor=17;state.kit_armor=17;
    put(kits[1]+28,17u);now+=1001;applyArmor(true);
    assert(state.want_armor==38);
    state.armor=38;now+=1001;applyArmor(true);
    state.kit_armor=38;loadArmor(nullptr);now+=1001;applyArmor(true);
    memcpy(&value,kits[1]+28,4);
    assert(value==17&&state.want_armor==0xffffffffu&&state.want_second==7);
    // Prefer the corroborated worn variant; ambiguous unworn variants are unknown.
    loadArmor(nullptr);state.want_armor=0xffffffffu;state.armor=1;state.kit_armor=1;
    put(kits[0]+16,kitNames[1].id);put(kits[0]+28,1u);put(kits[1]+28,0u);
    put(manager+0x978,100u);now+=1001;applyArmor(true);
    assert(kitBase.at(kitNames[1].name)==1);
    put(manager+0x8e8,2u);now+=1001;applyArmor(true);
    assert(kitBase.count(kitNames[1].name)==0);
}
