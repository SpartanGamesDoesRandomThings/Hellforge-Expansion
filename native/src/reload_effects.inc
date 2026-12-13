// SDK 20 StartReload starts the WeaponReload record's ability synchronously.
// Keep the speed adjustment local to that call, never the shared reload record.
namespace reload_effects {
constexpr unsigned indices[]={25,27,32};
static_assert(effects[25].key==0xCC530B21u&&effects[27].key==0xB4F88129u&&effects[32].key==0x35F17BECu);
struct Context {
    uint32_t avatar=0,weapon=0,ability=0,selection=0;
    float factor=1;
};
struct Evidence {
    unsigned starts=0,matched=0,scaled=0;
    float lastInput=0,lastOutput=0;
};
Evidence evidence[3]{};
thread_local Context current;
HfFn_StartReload originalReload=nullptr;
HfFn_StartAbility originalAbility=nullptr;
HfFn_EntityDescriptor descriptor=nullptr;
HfFn_WeaponReloadRecord record=nullptr;
std::atomic<bool> ready{};
HfWeaponEvent held{};
std::mutex heldLock;
static float factorFor(unsigned index){
    const auto local=selected[index].load();
    std::lock_guard<std::mutex> lock(armorProfileGuard);
    const auto slot=local?local:(activeArmorName?activeArmorProfile[index]:0u);
    return slot?attributes[index][slot-1].value:1.f;
}
static Context resolve(uint32_t weapon){
    const auto avatar=active.load();
    if(!ready.load()||!avatar||!weapon)return {};
    HfWeaponEvent item;
    {std::lock_guard<std::mutex> lock(heldLock);item=held;}
    if(item.avatar!=avatar||item.entity!=weapon||!item.resource||item.selection<1||item.selection>3)return {};
    HfSession session{};
    api->session(owner,&session);
    if(session.role!=HF_SESSION_SOLO||api->game_state(owner)!=HF_STATE_MISSION)return {};
    const float factor=factorFor(indices[item.selection-1]);
    if(factor==1||!std::isfinite(factor)||factor<=0)return {};
    if(hfecapture::researchEnabled.load()){std::lock_guard<std::mutex> lock(armorProfileGuard);if(hfecapture::researchEnabled.load())armor_effect_profiles::count(evidence[item.selection-1].starts);}
    auto desc=descriptor(weapon);
    uint64_t resource=0;
    uint32_t entity=0,ability=0;
    if(!desc||!read(uintptr_t(desc),resource)||resource!=item.resource||
       !read(uintptr_t(desc)+8,entity)||entity!=weapon)return {};
    const auto data=uintptr_t(record(desc));
    if(!data||!read(data+offsetof(HfWeaponReload,ability),ability)||!ability||ability>4095)return {};
    return {avatar,weapon,ability,item.selection,factor};
}
static void start(void* reloads,uint32_t weapon,uint8_t force){
    const auto saved=current;
    current=resolve(weapon);
    originalReload(reloads,weapon,force);
    current=saved;
}
static uint64_t abilityStart(void* manager,uint32_t entity,uint32_t ability,uint32_t mode,float speed,uint64_t s6,uint64_t s7){
    if(current.weapon&&current.avatar==active.load()&&mode==1&&ability==current.ability&&
       (entity==current.weapon||entity==current.avatar)){
        const auto context=current;
        current={}; // At most one matching start per reload, even on re-entry.
        const float scaled=speed*context.factor;
        const bool valid=speed>0&&scaled>0&&std::isfinite(scaled);
        if(hfecapture::researchEnabled.load()){
            std::lock_guard<std::mutex> lock(armorProfileGuard);
            if(hfecapture::researchEnabled.load()){
                auto& observed=evidence[context.selection-1];
                armor_effect_profiles::count(observed.matched);
                if(valid){observed.lastInput=speed;observed.lastOutput=scaled;armor_effect_profiles::count(observed.scaled);}
            }
        }
        if(valid)speed=scaled;
    }
    return originalAbility(manager,entity,ability,mode,speed,s6,s7);
}
static void install(HfMod* mod){
    static bool attempted=false;
    if(attempted||!api->build_id()||std::strcmp(api->build_id(),"25480438"))return;
    if(std::none_of(std::begin(indices),std::end(indices),[](unsigned i){return factorFor(i)!=1;}))return;
    attempted=true;
    descriptor=hf_fn_EntityDescriptor(mod);
    record=hf_fn_WeaponReloadRecord(mod);
    if(!descriptor||!record||hf_hook_StartReload(mod,start,&originalReload,0)||
       hf_hook_StartAbility(mod,abilityStart,&originalAbility,0)){
        api->log(mod,"Reload speed unavailable. Keeping native reload timing.");
        return;
    }
    ready=true;
}
}
