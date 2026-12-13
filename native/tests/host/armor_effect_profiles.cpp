#include "../../src/armor_effect_profiles.h"
#include <cassert>
#include "../../src/armor_effect_menu.h"
#include <limits>
#include "../../src/effect_tuner.h"
#include "../../src/state.h"
struct Effect {const char* name;uint32_t key,op,count;double values[20];};
constexpr Effect effects[]={
#include "../../src/effects.inc"
};
int main(){
    using namespace armor_effect_profiles;
    constexpr size_t N=sizeof(effects)/sizeof(*effects);
    static_assert(N>=38);
    unsigned numericCount=0;
    for(const auto& spec:armor_menu::specs){
        const auto* tuner=effect_tuner::find(spec.name,int(spec.count)+1);
        assert(effect_tuner::find(key(spec.name),int(spec.count)+1)==tuner);
        assert(effect_tuner::binary(spec.name)==(!spec.op&&spec.count==2));
        assert(effect_tuner::binary(key(spec.name))==effect_tuner::binary(spec.name));
        if(!spec.op){assert(!tuner&&effect_range::limit(spec)==spec.count);continue;}
        assert(effect_tuner::find(spec.name,0)==tuner&&effect_tuner::find(key(spec.name),0)==tuner);
        const auto cap=effect_range::maximum(spec);
        const auto bounds=effect_tuner::sliderRange(tuner,0,effect_range::limit(spec));
        assert(bounds.visible()&&bounds.low==spec.values[0]);
        if(spec.key==0xAFAE3B47u)assert(bounds.high==8.5&&cap==1000);
        else assert(bounds.high==cap);
        assert(cap>spec.values[spec.count-1]);
        assert(effect_tuner::amount(spec,effect_tuner::closest(spec,cap+10))==cap);
        int slot=effect_tuner::closest(spec,spec.values[0]);
        for(unsigned tick=0;tick<unsigned((cap-spec.values[0])*effect_range::units(spec));++tick){
            const auto next=effect_tuner::step(spec,slot,1);
            assert(next>0&&unsigned(next)<=effect_range::limit(spec));
            assert(std::abs(effect_tuner::amount(spec,next)-effect_tuner::amount(spec,slot)-1./effect_range::units(spec))<1e-9);
            assert(effect_tuner::step(spec,next,-1)==slot);
            slot=next;
        }
        assert(effect_tuner::amount(spec,slot)==cap);
        ++numericCount;
        assert(tuner==&spec);
        assert(effect_tuner::display(spec,0).find("Stock")==std::string::npos);
        for(unsigned i=0;i<spec.count;++i){
            assert(effect_tuner::closest(spec,spec.values[i])==int(i+1));
            assert(effect_tuner::amount(spec,i+1)==spec.values[i]);
            assert((effect_tuner::display(spec,i+1).find("Stock")!=std::string::npos)==(spec.values[i]!=effect_tuner::baseline(spec)));
        }
    }
    assert(numericCount==35);
    assert(!effect_tuner::sliderRange(nullptr,0,10001).visible());
    assert(effect_tuner::sliderRange(nullptr,-5000,5000).visible());
    assert(effect_tuner::step(armor_menu::specs[0],0,5)==2);
    assert(effect_tuner::closest(armor_menu::specs[0],30)==11);
    struct Label {double value;const char* label;};
    const Label choices[]={{6,"Engineering Kit"},{17,"Integrated Explosives"},
                           {36,"Concussive Padding, Grenadier"},{38,"Oxygenator"}};
    assert(armor_menu::heading(armor_menu::slide,choices,4)=="Oxygenator");
    assert(armor_menu::heading(effects[5].name,choices,4)==
           "Shared by Engineering Kit + Integrated Explosives + Concussive Padding, Grenadier");
    static_assert(effects[0].values[10]==30&&effects[0].values[14]==100);
    static_assert(effects[33].key==0xF6D67313u&&effects[33].values[8]==4);
    static_assert(effects[36].key==0x6938BD56u&&effects[36].count==1&&effects[36].values[0]==0);
    assert(armor_menu::group(armor_menu::rating)=="Additional armor effects / Shared by 5 passives");
    assert(armor_menu::group(armor_menu::slide)=="Additional armor effects / 1 passive");
    assert(armor_menu::sources(armor_menu::rating)==5);
    assert(armor_menu::sources(armor_menu::slide)==1);
    assert(armor_menu::sources("extended.diver.effect_grenade_capacity")==3);
    for(const auto& effect:effects)assert(armor_menu::sources(effect.name)>0);
    assert(std::string(effects[22].name)=="extended.diver.effect_impact_resistance");
    for(size_t i=0;i<N;++i){
        assert(effects[i].count<=20);
        for(size_t j=0;j<i;++j)assert(effects[j].key!=effects[i].key);
    }
    assert(damageKey(4)==effects[3].key&&damageKey(5)==effects[22].key&&!damageKey(8));
    assert(scaleDamage(-1,0)==-1&&scaleDamage(3,0)==0&&scaleDamage(1,0.25)==1);
    assert(scaleDamage(40,0.5)==20&&scaleDamage(INT32_MAX,4)==INT32_MAX);
    assert(ratingMatches(1,1,1,effects[0].key)&&!ratingMatches(1,9,1,effects[0].key));
    assert(!ratingMatches(1,1,9,effects[0].key)&&!ratingMatches(1,1,1,effects[1].key));
    Modifier timed{};
    assert(compose({1,3,2,0},{1,3,3,0},timed)&&timed.value==5);
    assert(!compose({1,0,0,0},{1,0,1,0},timed));
    assert(key(effects[0].name)=="extended.armor.effect_armor_rating");
    assert(isKey(key(effects[0].name))&&!isKey(effects[0].name));
    assert(choice(0,11)==0&&choice(1,11)==1&&choice(11,11)==11);
    assert(choice(12,11)==0&&choice(1.5,11)==0&&choice(std::numeric_limits<double>::infinity(),11)==0);
    hfjson::Value config;config.kind=hfjson::Value::Object;
    config.At("A").At(key(effects[0].name))=hfjson::Value::MakeNumber(4,true);
    config.At("A").At(key(effects[5].name))=hfjson::Value::MakeNumber(3,true);
    config.At("B").At(key(effects[6].name))=hfjson::Value::MakeNumber(3,true);
    config.At("B").At("extended.armor.slot_1")=hfjson::Value::MakeNumber(9,true);
    config.At("B").At(effects[0].name)=hfjson::Value::MakeNumber(11,true);
    hfjson::Value roundtrip;std::string error;
    assert(hfjson::Parse(hfjson::Write(config),&roundtrip,&error));
    assert(roundtrip.kind==hfjson::Value::Object&&roundtrip.Find("A",hfjson::Value::Object)&&roundtrip.Find("B",hfjson::Value::Object));
    std::map<uint32_t,Profile<N>> profiles{{1,read(roundtrip.Find("A"),effects)},{2,read(roundtrip.Find("B"),effects)}};
    auto a=select(profiles,1,true),b=select(profiles,2,true);
    assert(a[0]==4&&a[5]==3&&a[6]==0&&b[0]==0&&b[5]==0&&b[6]==3);
    assert(!any(select(profiles,0,true))&&!any(select(profiles,3,true))&&!any(select(profiles,1,false)));
    roundtrip.At("A").Erase(key(effects[0].name));
    profiles[1]=read(roundtrip.Find("A"),effects);
    assert(select(profiles,1,true)[0]==0&&select(profiles,1,true)[5]==3&&select(profiles,2,true)[6]==3);
    // Exercise the actual runtime tuning snapshot, separate from JSON serialization.
    change_tuning("A",key(effects[0].name).c_str(),4,false);
    change_tuning("B",key(effects[6].name).c_str(),3,false);
    hfjson::Value snapshot;assert(take_tuning(snapshot));
    assert(read(snapshot.Find("A"),effects)[0]==4&&read(snapshot.Find("B"),effects)[6]==3);
    change_tuning("A",key(effects[0].name).c_str(),0,true);
    assert(take_tuning(snapshot));
    assert(read(snapshot.Find("A"),effects)[0]==0&&read(snapshot.Find("B"),effects)[6]==3);
    History<N,2> history;
    Observation<N> record;record.kit=1;record.kitPassive=7;record.appliedPassive=7;record.profile=a;
    record.counts[5].native=42;history.preserve(record);
    record.kit=2;record.profile=b;record.counts={};record.counts[6].supplied=19;history.preserve(record);
    assert(history.records.size()==2&&history.records.front().counts[5].native==42);
    record.kit=0;history.preserve(record);assert(history.dropped==0);
    record.kit=1;record.profile=a;history.preserve(record);
    assert(history.dropped==1&&history.records.size()==2&&history.records.front().counts[6].supplied==19);
    // Same-op composition: additive capacity, multiplicative resistance.
    const Modifier medic{effects[6].key,1,2.0f,123}, extra{effects[6].key,1,4.0f,0};
    Modifier combined{};
    assert(compose(medic,extra,combined)&&combined.value==6.0f&&combined.text==123&&medic.value==2.0f);
    const Modifier fortified{effects[3].key,2,0.5f,456}, resistance{effects[3].key,2,0.25f,0};
    assert(compose(fortified,resistance,combined)&&combined.value==0.125f&&combined.text==456);
    assert(!compose(medic,resistance,combined));
    assert(!compose(medic,{medic.key,2,4,0},combined));
    assert(!compose(medic,{medic.key,1,std::numeric_limits<float>::infinity(),0},combined));
    assert(compose(fortified,{fortified.key,2,0,0},combined)&&combined.value==0);
    CompositionCache<2> cache;
    auto* first=cache.resolve(medic,extra);assert(first&&first->value==6);
    assert(cache.resolve(medic,extra)==first);
    auto* second=cache.resolve(fortified,resistance);assert(second&&second->value==0.125f);
    assert(!cache.resolve(medic,{medic.key,1,8,0}));
    assert(first->value==6&&second->value==0.125f&&cache.rows.size()==2);
}
