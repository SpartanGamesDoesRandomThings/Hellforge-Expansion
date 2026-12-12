#include "../../src/armor_effect_profiles.h"
#include <cassert>
#include <limits>
struct Effect {const char* name;uint32_t key,op,count;double values[20];};
constexpr Effect effects[]={
#include "../../src/effects.inc"
};
int main(){
    using namespace armor_effect_profiles;
    constexpr size_t N=sizeof(effects)/sizeof(*effects);
    static_assert(N==23);
    assert(key(effects[0].name)=="extended.armor.effect_armor_rating");
    assert(isKey(key(effects[0].name))&&!isKey(effects[0].name));
    assert(choice(0,11)==0&&choice(1,11)==1&&choice(11,11)==11);
    assert(choice(12,11)==0&&choice(1.5,11)==0&&choice(std::numeric_limits<double>::infinity(),11)==0);
    hfjson::Value config;
    config.At("A").At(key(effects[0].name))=hfjson::Value::MakeNumber(4,true);
    config.At("A").At(key(effects[5].name))=hfjson::Value::MakeNumber(3,true);
    config.At("B").At(key(effects[6].name))=hfjson::Value::MakeNumber(3,true);
    config.At("B").At("extended.armor.slot_1")=hfjson::Value::MakeNumber(9,true);
    config.At("B").At(effects[0].name)=hfjson::Value::MakeNumber(11,true);
    hfjson::Value roundtrip;std::string error;
    assert(hfjson::Parse(hfjson::Write(config),&roundtrip,&error));
    std::map<uint32_t,Profile<N>> profiles{{1,read(roundtrip.Find("A"),effects)},{2,read(roundtrip.Find("B"),effects)}};
    auto a=select(profiles,1,true),b=select(profiles,2,true);
    assert(a[0]==4&&a[5]==3&&a[6]==0&&b[0]==0&&b[5]==0&&b[6]==3);
    assert(!any(select(profiles,0,true))&&!any(select(profiles,3,true))&&!any(select(profiles,1,false)));
    roundtrip.At("A").Erase(key(effects[0].name));
    profiles[1]=read(roundtrip.Find("A"),effects);
    assert(select(profiles,1,true)[0]==0&&select(profiles,1,true)[5]==3&&select(profiles,2,true)[6]==3);
}
