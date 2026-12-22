#include "hellforge_mod.h"
#include "json.h"
#include <windows.h>
#include <atomic>
#include <map>
#include <set>
#include <mutex>
#include <array>
#include <cmath>
#include "support_ammo.h"
#include "ammo_wheel_snapshot.h"
#include "ammo_native_cycle.h"

namespace {
HfMod* self;
const HfApi* api;
HfFn_WeaponProjectileType nextRound;
HfFn_ProjectileFire nextFire;
HfFn_WeaponFunctionValue functionValue;
HfFn_WeaponFunctionPress functionPress;
HfFn_EntityDescriptor descriptor;
HfFn_WeaponDataRecord weaponData;
std::map<uint64_t,std::string> names;
std::map<uint32_t,std::string> labels;
std::map<std::string,std::string> hudIcons;
std::string visibleIcon;
std::set<uint64_t> standardWeapons;
std::map<uint32_t,uint64_t> packages;
uint64_t resource=0,until=0,sessionEpoch=1,revision=1;
uint32_t weapon=0,previousAvatar=0;
// SHODAN Stat Editor and HD2Runtime feed catalog (SkyeShade): the Stoker's
// projectile parent and spray subweapon are separate entity resources.
constexpr uint64_t stokerMain=UINT64_C(0x8A307BD1811A5FE9),stokerStream=UINT64_C(0x992B6F65A5BAB53D);
uint32_t tracedStokerEntity=0;
uint64_t tracedStokerResource=0;
std::optional<uint32_t> tracedStokerFunction;
std::map<uint64_t,uint32_t> remembered;
std::map<uint64_t,ammo_wheel::Slots> physicalSlots;
std::mutex previewMutex;
ammo_wheel::EquippedPreview equippedPreview;
void invalidatePreview(){std::lock_guard<std::mutex> lock(previewMutex);equippedPreview={};}
std::mutex requestMutex;
std::optional<ammo_wheel::Request> queued;
std::set<uint64_t> changedRates;
std::optional<uint32_t> previousNative;
ammo_wheel::NativeCycle nativeCycle;
ammo_wheel::NativeCycleBinding previousBinding{};
std::atomic<unsigned> nativeCycleMode{1}; // 0 independent, 1 actual ammo selectors only
unsigned previousMode=1;
bool initialized=false,primaryPressBlocked=false;
uint32_t loadingRound=0;
int screen=0;
std::atomic<uint64_t> overrideShot{};
std::atomic<uint32_t> lastOverride{};
uint32_t firedType(uint64_t unused,uint32_t entity)
{
    auto original=nextRound(unused,entity);
    auto replacement=overrideShot.load();
    if(original && entity && uint32_t(replacement>>32)==entity){lastOverride=(uint32_t)replacement;return (uint32_t)replacement;}
    return original;
}

// Launcher firing paths can supply a projectile explicitly and skip the usual round resolver.
void fire(void* manager,uint32_t entity,uint8_t a,uint64_t b,uint32_t c,uint32_t type,
          uint64_t d,uint32_t e,float f,float g,float h)
{
    const uint64_t replacement=overrideShot.load();
    if (entity && uint32_t(replacement>>32)==entity){type=uint32_t(replacement);lastOverride=type;}
    nextFire(manager,entity,a,b,c,type,d,e,f,g,h);
}

void clear()
{
    overrideShot=0;loadingRound=0;previousNative.reset();previousBinding={};nativeCycle.reset();initialized=false;primaryPressBlocked=false;
    ++revision;
}
void invalidateOwner(bool newSession){
    clear();invalidatePreview();
    if(newSession){++sessionEpoch;remembered.clear();tracedStokerEntity=0;tracedStokerResource=0;tracedStokerFunction.reset();}
}
void caption(const std::string& name,uint32_t projectile=0)
{
    if (api->version<19 || api->size<offsetof(HfApi,ui_close)+sizeof(api->ui_close) || !api->ui_open) return;
    if (!screen) screen=api->ui_open(self,"ammo.xaml",HF_UI_OVERLAY);
    if (screen>0) {
        api->ui_set(self,screen,"","Visibility","Visible");
        auto donor=labels.find(projectile);
        auto icon=donor==labels.end()?hudIcons.end():hudIcons.find(donor->second);
        auto held=names.find(resource);
        if(icon==hudIcons.end() && held!=names.end())icon=hudIcons.find(held->second);
        std::string nextIcon=icon==hudIcons.end()?"":icon->second;
        if(nextIcon!=visibleIcon){
            if(!visibleIcon.empty())api->ui_set(self,screen,visibleIcon.c_str(),"Visibility","Collapsed");
            if(!nextIcon.empty())api->ui_set(self,screen,nextIcon.c_str(),"Visibility","Visible");
            visibleIcon=nextIcon;
        }
        api->ui_set(self,screen,"Ammo","Text",name.c_str());
        until=GetTickCount64()+2200;
    }
}
// Each disposable receives the additional rounds once. Picking a partially spent launcher back up
// must never refill it. Use the same capacity and entity identity as the native F8 control.
void initializeLauncher()
{
    static const std::map<uint64_t,int> launchers{
        {UINT64_C(0x80932FA0ED6901D3),1},{UINT64_C(0x7617642765AC38C7),1},
        {UINT64_C(0xB2B5E0D185605F9E),1},{UINT64_C(0x5990123D142B16CB),4}};
    static std::set<std::pair<uint64_t,uint32_t>> seen;
    auto found=launchers.find(resource);
    if (found==launchers.end() || seen.count({resource,weapon})) return;
    const HfField field{"WeaponMagazineComponentData",25480438,136,4,HF_TYPE_U32,0};
    HfLiveValue value{};
    if (!api->get_live(self,resource,&field,&value)) return;
    if (value.now.number==value.base.number || value.now.number<=found->second) return;
    auto capacity=hf_fn_MagazineCapacity(self);
    auto rounds=hf_fn_MagazineRounds(self);
    auto add=hf_fn_AddMagazineRounds(self);
    auto manager=hf_global_WeaponManager(self);
    if (!manager || !capacity || !rounds || !add) return;
    int limit=capacity(nullptr,weapon), remaining=rounds(manager,weapon);
    if (limit<=0 || remaining<0) return;
    seen.emplace(resource,weapon);
    if (limit!=value.now.number || limit>2047 || limit<=found->second ||
        remaining!=found->second || value.now.number==value.base.number) return;
    add(nullptr,weapon,limit-remaining);
}
void requestShotHooks(HfMod* mod)
{
    static bool requested=false;
    if (requested) return;
    requested=true;
    if (hf_hook_ProjectileFire(mod,fire,&nextFire,0)) api->log(mod,"Explicit projectile selector unavailable.");
    if (hf_hook_WeaponProjectileType(mod,firedType,&nextRound,0)) api->log(mod,"Second programmable round unavailable.");
}
bool readyRound(uint32_t id){
    return !id || (labels.count(id) && (!packages.count(id) ||
        api->load_package(self,packages.at(id))==HF_PACKAGE_RESIDENT));
}
void publishRound(uint32_t id){
    overrideShot=id?((uint64_t(weapon)<<32)|id):0;
}
std::string roundName(uint32_t id)
{
    const auto it=labels.find(id);
    return it==labels.end() ? "Round "+std::to_string(id) : it->second;
}
}
ammo_wheel::EquippedPreview ammo_equipped_preview(){std::lock_guard<std::mutex> lock(previewMutex);return equippedPreview;}
uint32_t ammo_selected_projectile(){return (uint32_t)overrideShot.load();}
uint32_t ammo_last_override(){return lastOverride.load();}
bool ammo_request_extra(const ammo_wheel::Request& request){
    const auto view=ammo_equipped_preview();
    if(!view.resolve(request))return false;
    std::lock_guard<std::mutex> lock(requestMutex);queued=request;return true;
}
bool ammo_use(const char* target,uint32_t id){
    const auto view=ammo_equipped_preview();
    if(!target || view.weapon!=target || !view.available())return false;
    const auto list=view.choices();
    if(list.size()<2)return false;
    if(id==support_ammo::cycleRequest){
        auto it=std::find_if(list.begin(),list.end(),[&](const auto& e){return e.key==view.current();});
        if(it==list.end())return false;
        id=list[(size_t(it-list.begin())+1)%list.size()].projectile;
    }
    for(const auto& e:list)if(e.projectile==id)return ammo_request_extra({view.context(),e});
    return false;
}
void ammo_rate_changed(uint64_t ref){
    std::lock_guard<std::mutex> lock(requestMutex);
    changedRates.insert(ref);
}
// Bind the shortcut to the same immutable equipped snapshot as editor requests.
// A weapon, native mode or config change before the next tick invalidates it.
void ammo_advance(){
    const auto view=ammo_equipped_preview();
    const auto list=view.choices();
    if(list.size()<2)return;
    const auto it=std::find_if(list.begin(),list.end(),[&](const auto& e){return e.key==view.current();});
    if(it!=list.end())ammo_request_extra({view.context(),list[(size_t(it-list.begin())+1)%list.size()]});
}
void ammo_advance_standard(){ammo_advance();}
void ammo_native_cycle_mode(unsigned mode){nativeCycleMode.store(mode?1u:0u);}
void ammo_init(HfMod* mod)
{
    self=mod; api=HF_API(mod);
    std::string raw,why; hfjson::Value root;
    if (!hfjson::ReadFile(hfjson::Wide(api->mod_folder(mod))+L"\\ammo-index.json",&raw) || !hfjson::Parse(raw,&root,&why)) return;
    const auto* w=root.Find("weapons"); const auto* l=root.Find("labels");
    if (!w || !l) return;
    for (const auto& entry:w->members) names[strtoull(entry.first.c_str(),nullptr,16)]=entry.second.Str();
    for (const auto& entry:l->members) labels[strtoul(entry.first.c_str(),nullptr,10)]=entry.second.Str();
    if(const auto* standard=root.Find("standardWeapons"))
        for(const auto& name:standard->items)for(const auto& entry:names)
            if(entry.second==name.Str())standardWeapons.insert(entry.first);
    if(const auto* icons=root.Find("hudIcons"))for(const auto& e:icons->members)hudIcons.emplace(e.first,e.second.Str());
    if (const auto* p=root.Find("packages"))
        for (const auto& e:p->members) packages[strtoul(e.first.c_str(),nullptr,10)]=strtoull(e.second.Str().c_str(),nullptr,16);

}
void ammo_config(const hfjson::Value* group)
{
    if(!group){physicalSlots.clear();remembered.clear();invalidateOwner(false);return;}
    for(const auto& entry:names){
        const auto* obj=group->Find(entry.second);
        const bool standard=standardWeapons.count(entry.first)!=0;
        const bool support=support_ammo::indexedSupport(entry.second);
        // Only recipients already listed by the projectile index. Spray/beam/arc
        // and separate underbarrel resources require a separate typed adapter.
        const auto raw=obj?obj->GetNumber("extended.ammo.slots",standard||support?3:2):(standard||support?3:2);
        const unsigned count=support?support_ammo::count(raw):
            (std::isfinite(raw)&&raw>=0&&raw<=3&&floor(raw)==raw?(unsigned)raw:0u);
        std::array<double,ammo_wheel::maxExtras> values{};
        if(obj)for(unsigned j=0;j<values.size();++j)values[j]=obj->GetNumber(ammo_wheel::slotKeys[j],0);
        auto model=ammo_wheel::decodeSlots(count,values,[](uint32_t id){return labels.count(id)!=0;});
        auto old=physicalSlots.find(entry.first);
        if(old==physicalSlots.end() || old->second!=model){
            physicalSlots[entry.first]=model;
            const auto allowed=model.cycle();
            auto stillValid=[&](uint32_t id){return !id||std::find(allowed.begin(),allowed.end(),id)!=allowed.end();};
            const auto saved=remembered.find(entry.first);
            if(saved!=remembered.end()&&!stillValid(saved->second))remembered.erase(saved);
            if(entry.first==resource){
                // Changing a different slot must not reset the selected donor.
                // Invalidate queued requests, not a still-valid effective output.
                if(!stillValid(static_cast<uint32_t>(overrideShot.load()))){overrideShot=0;}
                if(!stillValid(loadingRound))loadingRound=0;
                ++revision;invalidatePreview();
            }
        }
    }
}
extern "C" void ammo_weapon(const HfWeaponEvent* ev)
{
    if(weapon!=ev->entity || resource!=ev->resource)invalidateOwner(false);
    weapon=ev->entity;resource=ev->resource;
}
static ammo_wheel::EquippedPreview observe(std::optional<uint32_t> native){
    ammo_wheel::EquippedPreview view;
    auto it=physicalSlots.find(resource);
    if(it==physicalSlots.end())return view;
    view.session=sessionEpoch;view.resource=resource;view.entity=weapon;view.revision=revision;
    view.weapon=names.at(resource);view.slots=it->second;
    view.extras=view.slots.extras([](uint32_t id){auto i=labels.find(id);return i==labels.end()?std::string{}:i->second;});
    view.nativeFunctionValue=native;view.nativeFunctionType=previousBinding.function;view.pendingExtra=loadingRound;
    auto active=overrideShot.load();if(uint32_t(active>>32)==weapon)view.activeExtra=uint32_t(active);
    return view;
}
extern "C" void ammo_tick(HfMod* mod,uint32_t avatar)
{
    if(screen>0 && until && GetTickCount64()>=until){api->ui_set(mod,screen,"","Visibility","Collapsed");until=0;}
    std::optional<ammo_wheel::Request> request;
    {std::lock_guard<std::mutex> lock(requestMutex);request.swap(queued);}
    HfSession session{};api->session(mod,&session);
    if(!avatar || session.role!=HF_SESSION_SOLO){
        if(previousAvatar){invalidateOwner(true);previousAvatar=0;}else {overrideShot=0;invalidatePreview();}
        return;
    }
    if(previousAvatar!=avatar){invalidateOwner(true);previousAvatar=avatar;request.reset();}
    if(resource==stokerMain||resource==stokerStream){
        if(weapon!=tracedStokerEntity||resource!=tracedStokerResource){
            tracedStokerEntity=weapon;tracedStokerResource=resource;tracedStokerFunction.reset();
            const HfField profile{"SprayWeaponComponentData",25480438,200,4,HF_TYPE_U32,0};
            HfLiveValue spray{};const int timing=api->get_live(mod,stokerStream,&profile,&spray);
            if(api->log)api->log(mod,"HFE Stoker channel observation: held %s entity %u; resource spray profile %g, read status %d (not live emitter proof)",resource==stokerMain?"parent":"underbarrel",weapon,timing?spray.now.number:0.,timing);
        }
    }else {tracedStokerEntity=0;tracedStokerResource=0;tracedStokerFunction.reset();}
    if(!weapon || !names.count(resource)){invalidateOwner(false);return;}
    if(!functionValue)functionValue=hf_fn_WeaponFunctionValue(mod);
    if(!functionPress)functionPress=hf_fn_WeaponFunctionPress(mod);
    if(!descriptor)descriptor=hf_fn_EntityDescriptor(mod);
    if(!weaponData)weaponData=hf_fn_WeaponDataRecord(mod);
    auto* manager=hf_global_WeaponDatas(mod);
    auto* desc=descriptor?(uint8_t*)descriptor(weapon):nullptr;
    uint64_t ref=0;uint32_t ent=0;
    if(desc && !api->read((uintptr_t)desc,&ref,8))api->read((uintptr_t)desc+8,&ent,4);
    auto* data=(uint8_t*)(weaponData && ref==resource && ent==weapon?weaponData(desc):nullptr);
    if(!manager || !data){invalidateOwner(false);return;}
    bool refresh=false;
    {std::lock_guard<std::mutex> lock(requestMutex);refresh=changedRates.erase(resource)!=0;}
    if(refresh){
        uint8_t flags=0;auto seed=hf_fn_ProjectileWeaponRateSeed(mod);auto projectiles=hf_global_ProjectileWeapons(mod);
        if(seed && projectiles && !api->read((uintptr_t)desc+0x14,&flags,1) && (flags&1))seed(projectiles,desc);
    }
    if(support_ammo::indexedSupport(names.at(resource)))initializeLauncher();
    uint32_t binding[2]{};
    const bool bindingKnown=!api->read((uintptr_t)data+184,binding,sizeof binding);
    if(!bindingKnown){binding[0]=binding[1]=0;} // unknown controls are not an ammo reset
    // HD2Runtime's WeaponFeedCapabilities lists Stoker left input 11. Observe
    // its value only; this is not yet proof of the active child emitter.
    if(resource==stokerMain&&bindingKnown&&functionValue){
        const unsigned input=binding[0]==11?0:binding[1]==11?1:2;
        std::optional<uint32_t> observed;
        if(input<2)observed=functionValue(manager,weapon,input);
        if(observed!=tracedStokerFunction){
            tracedStokerFunction=observed;
            if(api->log)api->log(mod,"HFE Stoker function-11 observation: side %u, value %u (diagnostic only)",input,observed.value_or(UINT32_MAX));
        }
    }
    // Only actual ammo selectors may advance ammo. Handling changes never do.
    const unsigned mode=nativeCycleMode.load();
    const auto route=ammo_wheel::cycleBinding({binding[0],binding[1]});
    const unsigned side=route.side;
    std::optional<uint32_t> native;
    if(side<2){
        if(functionValue){const auto state=functionValue(manager,weapon,side);if(state<=1)native=state;}
    }
    bool primaryAttempted=false;
    const bool ambiguous=(binding[0]==4||binding[0]==8)&&(binding[1]==4||binding[1]==8);
    auto primaryFeed=[&](){
        if(!bindingKnown||ambiguous)return false;
        if(route.side>=2)return true;
        if(native&&*native==0){primaryPressBlocked=false;return true;}
        if(primaryAttempted||primaryPressBlocked||!native)return false;
        primaryAttempted=true;
        const auto before=native;
        const bool ok=ammo_wheel::ensurePrimaryFeed(route,native,
            [&](unsigned function){
                if(!functionPress||!functionValue)return false;
                functionPress(manager,weapon,function);return true;
            },
            [&](unsigned input)->std::optional<uint32_t>{
                const auto state=functionValue(manager,weapon,input);
                return state<=1?std::optional<uint32_t>{state}:std::nullopt;
            });
        if(before!=native){previousNative=native;nativeCycle.baseline(route,native);}
        primaryPressBlocked=!ok;
        if(!ok&&api->log)api->log(mod,"HFE ammo: primary feed press did not confirm; waiting for explicit selection or native primary.");
        return ok;
    };
    auto slots=physicalSlots.find(resource);
    if(slots==physicalSlots.end()){invalidateOwner(false);return;}
    const auto rounds=slots->second.cycle();
    auto valid=[&](uint32_t id){return !id||std::find(rounds.begin(),rounds.end(),id)!=rounds.end();};
    auto show=[&](uint32_t id){
        publishRound(id);loadingRound=0;++revision;
        if(id)remembered[resource]=id;else remembered.erase(resource);
        if(api->log)api->log(mod,"HFE ammo selection: %s / %u",names.at(resource).c_str(),id);
        caption(id?roundName(id):"Native ammunition",id);
    };
    std::optional<uint32_t> nativeDesired;
    if(!initialized){
        initialized=true;previousBinding=route;previousMode=mode;previousNative=native;primaryPressBlocked=false;
        nativeCycle.baseline(route,native);
        auto old=remembered.find(resource);
        if(old!=remembered.end() && valid(old->second))loadingRound=old->second;
        else remembered.erase(resource);
    }else if(previousBinding!=route || previousMode!=mode){
        previousBinding=route;previousMode=mode;previousNative=native;primaryPressBlocked=false;
        nativeCycle.baseline(route,native);
        // Rebaseline changed controls without changing the active or pending projectile.
        ++revision;request.reset();
    }else if(previousNative!=native){
        const auto prior=previousNative;
        previousNative=native;
        const auto current=loadingRound?loadingRound:static_cast<uint32_t>(overrideShot.load());
        if(refresh||!prior||!native||primaryPressBlocked){nativeCycle.baseline(route,native);}
        else if(mode)nativeDesired=nativeCycle.update(route,native,rounds,current);
        else {nativeCycle.baseline(route,native);if(current&&route.side<2)nativeDesired=0u;}
        // Only a real observed ammo transition invalidates a competing direct request.
        if(!refresh&&prior&&native&&route.side<2){++revision;request.reset();}
    }
    // Defend against an invalidated slot even if a config producer updates the
    // slot table without going through the normal invalidation callback.
    // Avoid constructing names and slot lists just to test the active ID.
    const auto shot=overrideShot.load();
    uint32_t activeId=uint32_t(shot>>32)==weapon?uint32_t(shot):0;
    if(loadingRound&&!valid(loadingRound)){
        loadingRound=0;++revision;request.reset();nativeDesired.reset();
        nativeCycle.baseline(route,native);
    }
    if(activeId&&!valid(activeId)){
        activeId=0;
        // An invalid active donor must stop firing. A different valid pending
        // choice is still allowed to finish loading.
        publishRound(0);remembered.erase(resource);++revision;
        request.reset();nativeDesired.reset();nativeCycle.baseline(route,native);
    }
    if(rounds.empty()){
        if(overrideShot.load()||loadingRound)show(0);
        remembered.erase(resource);
    }else{
        std::optional<uint32_t> desired=nativeDesired;
        if(request&&!desired)desired=observe(native).resolve(*request);
        if(desired && valid(*desired)){
            primaryPressBlocked=false;
            if(!*desired){
                // Exhausting the HFE cycle returns to the primary feed. An
                // explicit factory switch in independent mode keeps its native feed.
                if(nativeDesired&&mode&&(activeId||loadingRound))primaryFeed();
                if(activeId||loadingRound)show(0);
                else remembered.erase(resource);
                nativeCycle.baseline(route,native);
            }else if(*desired==activeId){
                // Return to the already-active donor without restarting its package load.
                if(loadingRound){loadingRound=0;++revision;}
            }else if(*desired!=loadingRound){
                loadingRound=*desired;++revision;
            }
        }
        // If the user cycled the real ammo button while an HFE round was
        // effective, restore the primary feed before the game fires again.
        // Never touch a native secondary feed when no HFE round is effective.
        if(overrideShot.load()&&(!bindingKnown||ambiguous||(route.side<2&&(!native||*native!=0)))&&!primaryFeed()){
            const auto selected=static_cast<uint32_t>(overrideShot.load());
            publishRound(0);if(!loadingRound)loadingRound=selected;++revision;
            caption("Primary feed unavailable; ammo pending");
        }
        if(loadingRound){
            requestShotHooks(mod);
            if(!nextRound && !nextFire){loadingRound=0;++revision;caption("Projectile selector unavailable");}
            else if(readyRound(loadingRound)&&primaryFeed())show(loadingRound);
        }
    }
    auto view=observe(native);
    view.functions={binding[0],binding[1]};
    view.extraSide=ammo_wheel::freeAmmoSide(bindingKnown,{binding[0],binding[1]});
    {std::lock_guard<std::mutex> lock(previewMutex);equippedPreview=std::move(view);}
}
