// Exercise the production callbacks with a mock solo SDK. No game installation required.
#include "options.cpp"
#include <cassert>
static void testReload(HfApi& mock){
    namespace r=reload_effects;
    static struct {uint64_t resource;uint32_t entity;} desc{77,88};
    static HfWeaponReload data{};
    static float passed=0;
    static uint32_t phase=HF_STATE_MISSION;
    data.ability=123;
    mock.game_state=[](HfMod*){return phase;};
    mock.read=[](uintptr_t at,void* out,size_t n){memcpy(out,(void*)at,n);return 0;};
    r::descriptor=[](uint32_t){return reinterpret_cast<uint8_t*>(&desc);};
    r::record=[](void*)->void*{return &data;};
    r::originalAbility=[](void*,uint32_t,uint32_t,uint32_t,float speed,uint64_t a,uint64_t b){
        assert(a==5&&b==6);passed=speed;return uint64_t(7);
    };
    r::originalReload=[](void*,uint32_t weapon,uint8_t force){
        assert(force==0);
        for(auto other:{124u,125u}){
            assert(r::abilityStart(nullptr,weapon,other,1,2,5,6)==7&&passed==2);
        }
        r::abilityStart(nullptr,weapon,123,2,2,5,6);assert(passed==2);
        r::abilityStart(nullptr,99,123,1,2,5,6);assert(passed==2);
        r::abilityStart(nullptr,weapon,123,1,1.5f,5,6);
    };
    r::ready=true;
    HfWeaponEvent item{};item.entity=88;item.resource=77;item.avatar=45;
    for(unsigned selection=1;selection<=3;++selection){
        const auto i=r::indices[selection-1];
        item.selection=selection;observeReloadItem(item);
        activeArmorProfile[i]=effect_range::encode(effects[i],20);
        r::start(nullptr,88,0);assert(passed==30);
        r::abilityStart(nullptr,88,123,1,1,5,6);assert(passed==1);
        selected[i]=effect_range::encode(effects[i],0.5);
        r::start(nullptr,88,0);assert(passed==0.75f);
        selected[i]=0;
        r::start(nullptr,88,0);assert(passed==30);
        r::start(nullptr,90,0);assert(passed==1.5f);
        phase=0;r::start(nullptr,88,0);assert(passed==1.5f);phase=HF_STATE_MISSION;
        desc.resource=66;r::start(nullptr,88,0);assert(passed==1.5f);desc.resource=77;
        activeArmorProfile[i]=0;r::start(nullptr,88,0);assert(passed==1.5f);
        assert(r::evidence[selection-1].scaled==3);
    }
    r::ready=false;
}
static void testIntervals(){
    armor_samples::Trace t;
    t.observe(45,1,100,100);
    t.hit(45,42,0,false,4,30,15);t.observe(45,1,90,100);
    assert(t.history.size()==1&&t.history.back().submitted==15&&t.history.back().after==90);
    t.hit(45,42,0,false,4,30,15);t.hit(45,42,1,false,4,30,15);t.observe(45,1,80,100);
    t.hit(45,42,0,false,4,30,15);t.observe(46,1,80,100);
    assert(t.history.size()==1);
    for(int i=0;i<70;++i){t.hit(46,42,0,false,4,30,15);t.observe(46,1,80,100);}
    assert(t.history.size()==64);
}
int main(){
    HfApi mock{};
    mock.session=[](HfMod*,HfSession* s){s->role=HF_SESSION_SOLO;};
    api=&mock;
    nextPassiveValue=[](uint32_t,float base,uint32_t){return base;};
    nextAttribute=[](uint32_t,uint32_t,uint32_t)->void*{return nullptr;};
    initializeAttributes();
    active=45;activeArmorName=42;activeKitPassive=9;activeAppliedPassive=9;
    testIntervals();testReload(mock);
    activeArmorProfile[1]=effect_range::encode(effects[1],3.17);
    selected[1]=effect_range::encode(effects[1],12.34);
    assert(static_cast<Attribute*>(attribute(45,effects[1].key,3))->value==12.34f);
    selected[1]=0;
    assert(static_cast<Attribute*>(attribute(45,effects[1].key,3))->value==3.17f);
    activeArmorProfile[1]=0;
    activeArmorProfile[0]=effect_range::encode(effects[0],1000);
    assert(armorValue(9,2,effects[0].key)==1002);
    activeArmorProfile[0]=4;
    assert(armorValue(9,2,effects[0].key)==3&&armorValue(1,2,effects[0].key)==2);
    activeArmorProfile[0]=11;
    assert(armorValue(9,2,effects[0].key)==32);
    activeArmorProfile[0]=15;
    assert(armorValue(9,2,effects[0].key)==102);
    activeAppliedPassive=1;assert(armorValue(9,2,effects[0].key)==2);
    activeAppliedPassive=9;
    damageListener=true;activeArmorProfile[3]=3;
    HfDamagePreEvent e{};e.damage.kind=4;e.damage.target=45;e.damage.amount=100;
    protectDiver(nullptr,&e,nullptr);assert(e.damage.amount==50&&!e.cancel);
    assert(!attribute(45,effects[3].key,3));
    e.damage.target=22;protectDiver(nullptr,&e,nullptr);assert(e.damage.amount==50);
    e.damage.target=45;selected[3]=3;protectDiver(nullptr,&e,nullptr);assert(e.damage.amount==50);
    assert(attribute(45,effects[3].key,3)==&attributes[3][2]);
    activeArmorProfile[22]=1;e.damage.kind=5;protectDiver(nullptr,&e,nullptr);assert(e.cancel);
    for(size_t i=23;i<std::size(effects);i++){
        if(effects[i].key==armor_effect_profiles::deathDelayKey)continue;
        activeArmorProfile[i]=effects[i].count;
        assert(attribute(45,effects[i].key,3)==&attributes[i][effects[i].count-1]);
        assert(!attribute(44,effects[i].key,1));
    }
    // A zero-valued slide record must exist. Null means no slide boost.
    assert(attribute(45,0x6938BD56u,3)==&attributes[36][0]);
    assert(attribute(45,0xF6D67313u,3)==&attributes[33][8]);
    activeArmorProfile[36]=0;
    assert(!attribute(45,0x6938BD56u,3));
    assert(attribute(45,0xF6D67313u,3)==&attributes[33][8]);

    // A kit bonus stacks with a native row, but a global request retains
    // native precedence and never double-applies the per-kit request.
    mock.read=[](uintptr_t at,void* out,size_t n){memcpy(out,(void*)at,n);return 0;};
    static Attribute source{effects[5].key,1,2,0};
    nextAttribute=[](uint32_t,uint32_t,uint32_t)->void*{return &source;};
    activeArmorProfile[5]=3;
    auto* combined=static_cast<Attribute*>(attribute(45,effects[5].key,3));
    assert(combined&&combined->value==4&&source.value==2);
    selected[5]=3;
    assert(attribute(45,effects[5].key,3)==&source);
    assert(armorEvidence[5].composed==1&&armorEvidence[5].native==1);

    static_assert(effects[37].key==armor_effect_profiles::deathDelayKey);
    activeArmorProfile[37]=3;
    source={effects[37].key,3,1.5f,0};
    assert(attribute(45,source.key,1)==&source);
    activeArmorName=4118311236u;
    activeKitPassive=activeAppliedPassive=17;
    assert(attribute(45,source.key,1)==&attributes[37][2]);
    assert(attribute(45,source.key,3)==&source);
    selected[37]=5;
    assert(attribute(45,source.key,1)==&attributes[37][4]);
    nextAttribute=[](uint32_t,uint32_t,uint32_t)->void*{return nullptr;};
    assert(!attribute(45,source.key,1));

    // Slide overrides scale original values once, then restore on swap.
    mock.write=[](uintptr_t at,const void* in,size_t n){memcpy((void*)at,in,n);return 0;};
    activeArmorName=42;
    kitSlides[42]={2,1.5f};
    assert(!slideTuning(true).speed);
    assert(withSlideBoost(0,{2,0})==1&&withSlideBoost(0,{0,2})==1);
    assert(withSlideBoost(0,{})==0&&withSlideBoost(1,{})==1);
    activeArmorProfile[36]=withSlideBoost(0,kitSlides[42]);
    assert(slideTuning(true).speed==2&&!slideTuning(false).speed);
    localSlide.duration=3;
    assert(slideTuning(true).duration==3);
    slideScale=4;assert(slideTuning(true).speed==4);
    slideScale=0;localSlide={};
    float avatar[213]{};
    for(unsigned j=52;j<58;++j)avatar[j]=2;
    wanted.fill(-1);
    auto tick=[&](){apply(privateMove,uintptr_t(avatar),moveFields,wanted,true,slideTuning(true));};
    tick();tick();
    for(unsigned j=52;j<58;++j)assert(avatar[j]==(j%2?4:3));
    for(size_t i=0;i<std::size(moveFields);++i)if(moveFields[i].offset==212)wanted[i]=7;
    tick();assert(avatar[53]==7);
    wanted.fill(-1);activeArmorName=43;tick();
    for(unsigned j=52;j<58;++j)assert(avatar[j]==2);
}
