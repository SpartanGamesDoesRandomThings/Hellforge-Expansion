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
struct HfPassives{unsigned players=1,kit_armor=2;};
struct Api{
    bool get_passives(void*,HfPassives*){return true;}
    int write_u32_if(void*,uintptr_t,uint32_t,uint32_t){return 1;}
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
    for(int n=0;n<5;n++)a.At("extended.armor.slot_"+std::to_string(n+1))=hfjson::Value::MakeNumber(kitPassiveIds[n],true);
    auto& b=config.At(kitNames[1].name);b.At("extended.armor.stack_count")=hfjson::Value::MakeNumber(1,true);
    b.At("extended.armor.slot_1")=hfjson::Value::MakeNumber(11,true);
    loadArmor(&config);put(manager+0x978,100u);applyArmor(true);
    for(int n=0;n<5;n++)assert(wornExtras[n]==kitPassiveIds[n]);
    assert(kitBase.at(kitNames[1].name)==2);
    put(manager+0x978,101u);now+=1001;applyArmor(true);
    assert(wornExtras[0]==11 && wornExtras[1]==0);
    now+=1001;put(manager+0x8e8,2u);applyArmor(true);assert(wornExtras[0]==0);
    now+=1001;put(manager+0x8e8,1u);applyArmor(true);assert(wornExtras[0]==11);
    applyArmor(false);assert(wornExtras[0]==0);
    loadArmor(nullptr);now+=1001;applyArmor(true);assert(wornExtras[0]==0);
}
