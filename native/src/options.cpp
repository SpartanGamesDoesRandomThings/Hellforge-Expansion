#include "component_layout.h"
#include "hellforge_mod.h"
#include "json.h"
#include "state.h"
#include "perk_data.h"
#include "reaction_reference.h"
#include "knockback_policy.h"
#include "armor_effect_profiles.h"
#include "armor_samples.h"
#include "session_export.h"
#include <windows.h>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <map>
#include <algorithm>
#include <mutex>
#include <set>
#include <vector>
void ammo_config(const hfjson::Value*);
void ammo_init(HfMod*);

std::atomic<bool> fpRequested{}, unrestrictedBeacons{};
std::atomic<int> eyeCentimeters{24}, heightCentimeters{}, vehicleViews{};
std::atomic<bool> faceCamera{};
namespace {
const HfApi* api;
HfMod* owner;
HfFn_EntityAttribute nextAttribute;


std::atomic<uint32_t> active{};
std::atomic<bool> godMode{};
std::atomic<bool> knockbackEnabled{true};
std::atomic<int> knockbackState{0};
static bool damageListener=false;
static void scaleArmorHit(HfDamagePreEvent*);
static armor_samples::Trace hitTrace;

static void protectDiver(HfMod* mod,HfDamagePreEvent* event,void*){
    if(event->cancel || !event->damage.target || event->damage.target!=active.load())return;
    HfSession session{};api->session(mod,&session);
    if(session.role!=HF_SESSION_SOLO)return;
    if(godMode.load())event->cancel=1;
    else if(event->damage.amount>0)scaleArmorHit(event);
}
enum Kind { Byte=1, Integer, Fraction, Depth };
struct Field { const char* key; unsigned offset; float limit; Kind kind=Fraction; };
constexpr Field moveFields[]={
#include "movement.inc"
};
constexpr Field hitFields[]={
#include "reactions.inc"
};
constexpr Field waterFields[]={
#include "Water.inc"
};
constexpr Field dangerFields[]={
#include "Incoming.inc"
};
struct Effect { const char* name; uint32_t key, op, count; double values[20]; };
constexpr Effect effects[]={
#include "effects.inc"
};
using Attribute=armor_effect_profiles::Modifier;
// Allocate once at startup. SDK callbacks retain stable addresses.
std::vector<Attribute> attributes[std::size(effects)];
static void initializeAttributes(){
    for(size_t i=0;i<std::size(effects);++i){
        const auto& spec=effects[i];
        attributes[i].resize(effect_range::limit(spec));
        for(unsigned j=0;j<attributes[i].size();++j)
            attributes[i][j]={spec.key,spec.op,float(effect_range::decode(spec,j+1)),0};
    }
}
std::atomic<unsigned> selected[std::size(effects)]{};
using ArmorProfile=armor_effect_profiles::Profile<std::size(effects)>;
std::map<uint32_t,ArmorProfile> armorProfiles;
std::mutex armorProfileGuard;
ArmorProfile activeArmorProfile{};
uint32_t activeArmorName=0;
using ArmorObservation=armor_effect_profiles::Observation<std::size(effects)>;
std::array<armor_effect_profiles::Evidence,std::size(effects)> armorEvidence{};
armor_effect_profiles::History<std::size(effects)> armorHistory;
armor_effect_profiles::CompositionCache<> armorComposition;
uint32_t activeKitPassive=UINT32_MAX,activeAppliedPassive=UINT32_MAX;
struct Change { uint32_t base=0, last=0; bool held=false, conflict=false; };
template<size_t N> struct Track {
    uintptr_t address=0;
    std::array<Change,N> edits{};
    void bind(uintptr_t next) { if (address!=next) { edits={}; address=next; } }
};
Track<std::size(moveFields)> sharedMove, privateMove;
Track<std::size(hitFields)> reaction;
Track<std::size(waterFields)> waterTrack;
Track<std::size(dangerFields)> dangerTrack;
std::array<float,std::size(moveFields)> wanted;
std::mutex movementReadbackMutex;
std::map<std::string,MovementReadback> movementReadback;

// Observe only the same validated records already used by the gameplay handler.
template<size_t N> std::map<std::string,MovementReadback> sampleMovement(uintptr_t record,const Field (&fields)[N],const Track<N>& track){
    std::map<std::string,MovementReadback> next;
    for(size_t i=0;i<N;++i){
        const auto& f=fields[i];auto& v=next[f.key];uint32_t bits=0;
        if(!record || api->read(record+f.offset,&bits,f.kind==Byte?1:4))continue;
        auto decode=[&](uint32_t raw,double& value){
            if(f.kind==Byte || f.kind==Integer){value=raw;return true;}
            return hfe::movementNumber(raw,f.kind==Depth,value);
        };
        v.available=decode(bits,v.current);
        if(!v.available)continue;
        const auto& e=track.edits[i];
        if(!e.conflict && (!e.held || bits==e.last))
            v.baselineKnown=decode(e.held?e.base:bits,v.baseline);
    }
    return next;
}
static void publishMovement(const std::map<std::string,MovementReadback>& next){
    std::lock_guard<std::mutex> lock(movementReadbackMutex);
    for(const auto& item:next)movementReadback[item.first]=item.second;
}
template<size_t N> void observeMovement(uintptr_t record,const Field (&fields)[N],const Track<N>& track){
    publishMovement(sampleMovement(record,fields,track));
}
static void observeAvatarMovement(uintptr_t copy,uintptr_t base,bool enabled){
    auto shared=sampleMovement(base,moveFields,sharedMove);
    auto local=sampleMovement(enabled&&copy!=base?copy:0,moveFields,privateMove);
    static std::map<std::string,std::pair<float,hfe::MovementStatus>> last;
    const bool diagnostics=hfecapture::researchEnabled.load();
    if(!diagnostics&&!last.empty())last.clear();
    for(size_t i=0;i<std::size(moveFields);++i){
        const auto& field=moveFields[i];
        auto& sample=local[field.key];
        sample=hfe::movementSources(sample,shared.at(field.key));
        if(!diagnostics)continue; // still publish normal live values for the editor
        if(wanted[i]<0){last.erase(field.key);continue;}
        const auto status=hfe::movementStatus(sample,wanted[i]);
        auto old=last.find(field.key);
        if(old==last.end()||old->second.first!=wanted[i]||old->second.second!=status){
            api->log(owner,"Helldiver movement readback: %s requested %.9g status=%s active=%d value=%.9g template=%d value=%.9g",
                field.key,double(wanted[i]),hfe::movementStatusText(status),int(sample.available),sample.current,
                int(sample.templateKnown),sample.templateValue);
            recordMovementOutcome(field.key,wanted[i],sample);
            last[field.key]={wanted[i],status};
        }
    }
    publishMovement(local);
}
std::array<float,std::size(waterFields)> waterWanted;
std::array<float,std::size(dangerFields)> dangerWanted;
std::array<float,std::size(hitFields)> hitWanted;
float slideScale=0;
struct SlideTuning {float speed=0,duration=0;};
static unsigned withSlideBoost(unsigned manual,SlideTuning tuning){
    static_assert(effects[36].key==0x6938BD56u&&effects[36].count==1);
    return tuning.speed>0||tuning.duration>0?1u:manual;
}
static SlideTuning localSlide;
// Last resolved scales, captured on the game thread for the session export.
static std::atomic<float> resolvedSlideSpeed{},resolvedSlideDuration{};
static std::map<uint32_t,SlideTuning> kitSlides;
static SlideTuning readSlideTuning(const hfjson::Value* group,bool local){
    auto readScale=[&](const char* name){
        double n=group?group->GetNumber(name,0):0;
        return n>0&&n<=effect_range::slideMax?float(n):0.0f;
    };
    return {readScale(local?"extended.diver.effect_oxygenator_speed":"extended.armor.effect_oxygenator_speed"),
            readScale(local?"extended.diver.effect_oxygenator_duration":"extended.armor.effect_oxygenator_duration")};
}
static SlideTuning slideTuning(bool enabled){
    if(!enabled)return {};
    const SlideTuning common{slideScale,slideScale};
    if(slideScale>0)return common;
    std::lock_guard<std::mutex> lock(armorProfileGuard);
    static_assert(effects[36].key==0x6938BD56u);
    if(!activeArmorName||(!selected[36].load()&&!activeArmorProfile[36]&&activeAppliedPassive!=38))return {};
    auto it=kitSlides.find(activeArmorName);
    const auto kit=it==kitSlides.end()?SlideTuning{}:it->second;
    return {localSlide.speed>0?localSlide.speed:kit.speed,
            localSlide.duration>0?localSlide.duration:kit.duration};
}
unsigned assistance[2]{};
struct Beacon { unsigned id; const char* name; };
constexpr Beacon beacons[]={
#include "beacons.inc"
};
int appliedMode[std::size(beacons)]{};
void updateBeacons(bool solo)
{
    static uint64_t retry=0;
    static int last=-1;
    int desired=solo && unrestrictedBeacons.load()?1:0;
    if(desired==last && GetTickCount64()<retry)return;
    last=desired;retry=GetTickCount64()+1000;
    const HfField field{"StratagemDefinition",25480438,368,1,HF_TYPE_U8,0};
    for (size_t i=0;i<std::size(beacons);i++) {

        if (desired==appliedMode[i]) continue;
        if (appliedMode[i]) {
            if (!api->set_live(owner,beacons[i].id,&field,nullptr,0)) continue;
            appliedMode[i]=0;
        }
        if (!desired) continue;
        HfLiveValue live{};
        if (!api->get_live(owner,beacons[i].id,&field,&live) || live.mod || live.now.number!=live.base.number) continue;
        unsigned before=unsigned(live.now.number);
        HfValue next=HF_U8(desired==1 ? (before & ~2u) : (before | 2u));
        if (api->set_live(owner,beacons[i].id,&field,&next,0)) appliedMode[i]=desired;
    }
}
constexpr uint64_t diver=UINT64_C(0x4D1C334D294DFA97);

template<size_t N> void loadFields(const hfjson::Value* cfg,const Field (&fields)[N],std::array<float,N>& values)
{
    for (size_t i=0;i<N;i++) {
        double v=cfg ? cfg->GetNumber(fields[i].key,-1) : -1;
        values[i]=std::isfinite(v) && v>=0 && v<=fields[i].limit &&
            (fields[i].kind==Fraction || fields[i].kind==Depth || v==std::floor(v)) ? float(v) : -1;
    }
}

template<class T> bool read(uintptr_t at,T& v);
#include "armor.inc"
#include "reload_effects.inc"
#include "camera.inc"
#include "booster_names.inc"
static HfFn_IsBoosterActive nativeBooster;
static std::atomic<uint32_t> boosterSources[std::size(boosterNames)]{};
static std::atomic<bool> soloBoosters{};
static uint8_t boosterActive(uint64_t ctx,uint32_t id){
    if(auto native=nativeBooster(ctx,id))return native;
    if(!soloBoosters || id>=std::size(boosterNames))return 0;
    uint32_t sources=boosterSources[id].load();
    for(unsigned i=1;sources && i<std::size(boosterNames);++i){
        if((sources&(1u<<i)) && nativeBooster(ctx,i))return 1;
    }
    return 0;
}
void loadConfig(HfMod* mod)
{
    hfjson::Value current;
    if (!take_tuning(current)) return;
    const auto* group=&current;
    ammo_config(group);
    uint32_t sources[std::size(boosterNames)]{};bool any=false;
    for(unsigned i=1;i<std::size(boosterNames);++i)if(auto cfg=group->Find(boosterNames[i])){
        for(const char* key:{"extended.booster.first","extended.booster.second"}){
            auto id=(unsigned)cfg->GetNumber(key,0);
            if(id && id!=i && id<std::size(boosterNames)){sources[id]|=1u<<i;any=true;}
        }
    }
    for(unsigned i=0;i<std::size(boosterNames);++i)boosterSources[i]=sources[i];
    static bool requested=false;
    if(any&&!requested){requested=true;if(hf_hook_IsBoosterActive(mod,boosterActive,&nativeBooster,0))api->log(mod,"Booster query unavailable");}

    loadArmor(group);
    armorProfiles.clear();kitSlides.clear();
    for(const auto& kit:kitNames){
        const auto* entry=group->Find(kit.name);
        auto profile=armor_effect_profiles::read(entry,effects);
        auto slide=readSlideTuning(entry,false);
        profile[36]=withSlideBoost(profile[36],slide);
        if(slide.speed||slide.duration)kitSlides.emplace(kit.id,slide);
        if(armor_effect_profiles::any(profile))armorProfiles.emplace(kit.id,profile);
    }
    const auto* assist=group ? group->Find("Reload assistance") : nullptr;
    const char* keys[]={"extended.assist.primary","extended.assist.secondary"};
    for (unsigned i=0;i<2;i++) {
        double n=assist ? assist->GetNumber(keys[i],0) : 0;
        assistance[i]=n>=1 && n<=3 && std::floor(n)==n ? unsigned(n) : 0;
    }
    const auto* fields=group ? group->Find("Helldiver") : nullptr;
    localSlide=readSlideTuning(fields,true);
    loadFields(fields,moveFields,wanted);
    loadFields(fields,waterFields,waterWanted);
    if (waterWanted[2]>=0 && waterWanted[2]<0.1f) waterWanted[2]=-1;
    loadFields(fields,dangerFields,dangerWanted);
    // The settings toggle exclusively owns these legacy reaction controls.
    // Old preset values must never reactivate individual reaction overrides.
    hitWanted.fill(-1);
    const double scale=fields ? fields->GetNumber("extended.diver.slide_scale",0) : 0;
    slideScale=scale>0 && scale<=4 ? float(scale) : 0;
    for (size_t i=0;i<std::size(effects);i++) {
        double choice=fields ? fields->GetNumber(effects[i].name,0) : 0;
        const auto slot=armor_effect_profiles::choice(choice,effect_range::limit(effects[i]));
        selected[i]=i==36?withSlideBoost(slot,localSlide):slot;
    }
}

template<class T> bool read(uintptr_t at,T& v) { return at && api->read(at,&v,sizeof v)==0; }

#include "typed_record.inc"

// Use the supported build's exact table geometry when the launcher plan omits this component.
uintptr_t legacyHitRecord()
{
    uint32_t stride=0;
    uintptr_t official=api->component_record("HitReactComponentData",diver,&stride);
    if (official && stride==4836) return official;
    auto* entities=hf_global_EntityManager(owner);
    struct Entry { uint64_t key; uint32_t index,pad; };
    constexpr unsigned recordSize=4836;
    uintptr_t table=0;
    uint32_t extent=0, component=0;
    if (!entities || !read(reinterpret_cast<uintptr_t>(&entities->component_tables)+159*sizeof(void*),table) ||
        !table || !read(table-32,component) || component!=159 || !read(table-12,extent)) return 0;
    const unsigned perRecord=recordSize+2*sizeof(Entry),records=extent/perRecord,slots=2*records;
    if (!records || records>1024 || extent%perRecord>=16) return 0;
    std::vector<Entry> entries(slots);
    if (api->read(table,entries.data(),entries.size()*sizeof(Entry))) return 0;
    unsigned index=records;
    for (const auto& e:entries) {
        if (e.key && (e.index>=records || e.pad)) return 0;
        if (e.key==diver) { if (index!=records) return 0; index=e.index; }
    }
    if (index==records) return 0;
    for (const auto& e:entries) if (e.key && e.key!=diver && e.index==index) return 0;
    uintptr_t at=table+entries.size()*sizeof(Entry)+index*recordSize;
    uint32_t light=0,massive=0;
    uint8_t reacts=0,knockable=0;
    return read(at+4,light) && light==1 && read(at+40,massive) && massive==4 &&
        read(at+48,reacts) && reacts<=1 && read(at+4804,knockable) && knockable<=1 ? at : 0;
}

uintptr_t hitRecord()
{
    static int slot=159;
    uintptr_t at=typedRecord("HitReactComponentData",0xD57D0101,4836,0,slot);
    if (!at) return legacyHitRecord();
    uint32_t light=0,massive=0;
    uint8_t reacts=0,knockable=0;
    return read(at+4,light) && light==1 && read(at+40,massive) && massive==4 &&
        read(at+48,reacts) && reacts<=1 && read(at+4804,knockable) && knockable<=1 ? at : 0;
}

template<size_t N> void apply(Track<N>& state,uintptr_t record,const Field (&fields)[N],
    const std::array<float,N>& request,bool enabled,SlideTuning slide={},const Track<N>* parent=nullptr)
{
    state.bind(record);
    if (!record) return;
    for (size_t i=0;i<N;i++) {
        const Field& f=fields[i];
        Change& e=state.edits[i];
        const float scale=(f.offset==212||f.offset==220||f.offset==228)?slide.speed:slide.duration;
        const bool scaled=scale>0 && f.offset>=208 && f.offset<=228 && request[i]<0;
        if (!e.held && (!enabled || (request[i]<0 && !scaled))) { e={}; continue; }
        const size_t size=f.kind==Byte ? 1 : 4;
        uint32_t bits=0;
        if (api->read(record+f.offset,&bits,size)) continue;
        if (e.held && bits!=e.last) { e.held=false; e.conflict=true; }
        if (!enabled || (request[i]<0 && !scaled)) {
            if (e.held && api->write(record+f.offset,&e.base,size)) continue;
            e={}; continue;
        }
        if (e.conflict) continue;
        if (!e.held) {
            e.base=bits;
            if (parent && parent->edits[i].held && bits==parent->edits[i].last) e.base=parent->edits[i].base;
        }
        float value=request[i];
        if (scaled) { std::memcpy(&value,&e.base,4); value*=scale; }
        if (!std::isfinite(value) || value<0) continue;
        uint32_t desired=0;
        if (f.kind==Depth) value=-value;
        if (f.kind==Fraction || f.kind==Depth) std::memcpy(&desired,&value,4); else desired=uint32_t(value);
        if (bits!=desired && api->write(record+f.offset,&desired,size)) continue;
        e.last=desired; e.held=true;
    }
}

template<size_t N> void updateComponent(const char* name,uint32_t kind,unsigned stride,unsigned padding,
    const Field (&fields)[N], const std::array<float,N>& values,Track<N>& state,int& slot,int& status,bool enabled,bool observe=false)
{
    bool needed=state.address!=0||observe;
    for (float v:values) if (enabled && v>=0) needed=true;
    if (!needed) return;
    uintptr_t record=typedRecord(name,kind,stride,padding,slot);
    if (record && name[0]=='D') {
        float current[3];
        if (api->read(record+4,current,sizeof current) || !std::isfinite(current[0]) || !std::isfinite(current[1]) ||
            !std::isfinite(current[2]) || current[0]>0 || current[1]>0 || current[2]<0) record=0;
    }
    if (status!=int(record!=0)) {
        status=int(record!=0);
        api->log(owner,"%s record %s",name,record ? "resolved":"unavailable");
    }
    apply(state,record,fields,values,enabled);
    if(observe)observeMovement(record,fields,state);
    bool held=false;
    for (const auto& edit:state.edits) if (edit.held || edit.conflict) held=true;
    if (!held) state.bind(0);
}

// Read-only observations. Never infer a cap from an unchanged maximum alone.
struct LimbSnapshot {
    uint32_t kit=0;
    unsigned slot=0;
    bool local=false;
    std::array<HfLimbState,6> limbs{};
};
static std::deque<LimbSnapshot> limbHistory;
static void observeLimbs(HfMod* mod,uint32_t entity){
    static_assert(effects[8].key==0x86A99BB9u);
    if(!hfecapture::researchEnabled.load()||!entity||!api->limb_state)return;
    LimbSnapshot sample;
    {
        std::lock_guard<std::mutex> lock(armorProfileGuard);
        if(!activeArmorName)return;
        sample.kit=activeArmorName;
        const auto global=selected[8].load();
        sample.local=global!=0;
        sample.slot=global?global:activeArmorProfile[8];
    }
    for(unsigned i=0;i<sample.limbs.size();++i)
        if(!api->limb_state(mod,entity,i,&sample.limbs[i]))return;
    std::lock_guard<std::mutex> lock(armorProfileGuard);
    if(!hfecapture::researchEnabled.load())return;
    if(!limbHistory.empty()){
        const auto& last=limbHistory.back();
        if(last.kit==sample.kit&&last.slot==sample.slot&&last.local==sample.local&&
           std::equal(last.limbs.begin(),last.limbs.end(),sample.limbs.begin(),[](const HfLimbState& a,const HfLimbState& b){
               return a.health==b.health&&a.max_health==b.max_health&&a.injured==b.injured;
           }))return;
    }
    if(limbHistory.size()==64)limbHistory.pop_front();
    limbHistory.push_back(sample);
}
// Global Equipment Effects retain their exact precedence. Per-armor profiles
// compose compatible scalar rows only for the verified local solo carrier.
static void refreshArmorProfile(bool enabled){
    const bool build=api->build_id()&&!std::strcmp(api->build_id(),"25480438");
    const auto kit=verifiedArmorName(enabled&&build);
    const auto next=armor_effect_profiles::select(armorProfiles,kit,enabled&&build);
    HfPassives pv{};
    const bool known=kit&&api->get_passives(owner,&pv)&&pv.players==1;
    const uint32_t primary=known?pv.kit_armor:UINT32_MAX;
    const uint32_t applied=known?pv.armor:UINT32_MAX;
    std::lock_guard<std::mutex> lock(armorProfileGuard);
    if(kit!=activeArmorName||next!=activeArmorProfile||primary!=activeKitPassive||applied!=activeAppliedPassive){
        if(hfecapture::researchEnabled.load())armorHistory.preserve({activeArmorName,activeKitPassive,activeAppliedPassive,activeArmorProfile,armorEvidence});
        activeArmorName=kit;activeArmorProfile=next;armorEvidence={};
        activeKitPassive=primary;activeAppliedPassive=applied;
    }
}
// Rating reads the kit via PassiveValue, bypassing EntityAttribute. This
// SDK callback supplies a passive ID, not an entity. Restrict it to the
// verified solo kit and matching applied slot, including during swaps.
static HfFn_PassiveValue nextPassiveValue=nullptr;
// The same winning slot drives both the rating and its extended protection.
// Caller holds armorProfileGuard. Global effects only fill missing native rows.
static unsigned ratingSlot(unsigned global){
    if(!activeArmorName||!armor_effect_profiles::ratingMatches(activeKitPassive,activeAppliedPassive,
        activeKitPassive,effects[0].key))return 0;
    if(!global)return activeArmorProfile[0];
    for(const auto& entry:kPerkEntries)if(entry.id==activeKitPassive)
        for(unsigned j=0;j<entry.modifiers;++j)
            if(kPerkItems[entry.first+j][0]==effects[0].key)return 0;
    return global;
}
static float armorValue(uint32_t passive,float base,uint32_t key){
    const float original=nextPassiveValue(passive,base,key);
    if(key!=effects[0].key||!active.load()||!std::isfinite(original))return original;
    std::lock_guard<std::mutex> lock(armorProfileGuard);
    if(passive!=activeKitPassive)return original;
    const auto global=selected[0].load();
    const auto slot=ratingSlot(global);
    if(!slot)return original;
    if(!global&&hfecapture::researchEnabled.load())armor_effect_profiles::count(armorEvidence[0].ratingReads);
    return original+attributes[0][slot-1].value;
}
static void scaleArmorHit(HfDamagePreEvent* event){
    auto& hit=event->damage;
    const int incoming=hit.amount;
    const auto key=armor_effect_profiles::damageKey(hit.kind);
    std::lock_guard<std::mutex> lock(armorProfileGuard);
    if(!activeArmorName)return;
    const auto local=selected[0].load();
    const auto slot=ratingSlot(local);
    double factor=1;
    if(slot&&nextPassiveValue&&armor_effect_profiles::extendedHit(hit.kind)){
        factor=armor_effect_profiles::extendedFactor(effect_range::decode(effects[0],slot));
        if(factor<1&&!local&&hfecapture::researchEnabled.load())armor_effect_profiles::count(armorEvidence[0].damageEvents);
    }
    if(key)for(size_t i=0;i<std::size(effects);++i)if(effects[i].key==key){
        const auto choice=activeArmorProfile[i];
        if(choice&&!selected[i].load()){
            factor*=effect_range::decode(effects[i],choice);
            if(hfecapture::researchEnabled.load())armor_effect_profiles::count(armorEvidence[i].damageEvents);
        }
        break;
    }
    hit.amount=armor_effect_profiles::scaleDamage(incoming,factor);
    if(!hit.amount)event->cancel=1;
    if(hfecapture::researchEnabled.load())hitTrace.hit(hit.target,activeArmorName,slot,slot&&local,hit.kind,incoming,hit.amount);
}
static void* armorAttribute(size_t i,void* native,bool global){
    std::lock_guard<std::mutex> lock(armorProfileGuard);
    const auto choice=activeArmorProfile[i];
    if(!choice)return native;
    auto& evidence=armorEvidence[i];
    // Never alter original global effect semantics, including native precedence.
    if(global){
        if(hfecapture::researchEnabled.load())armor_effect_profiles::count(native?evidence.native:evidence.global);
        return native;
    }
    // The event already scales this hit before native gear. Do not multiply twice.
    if(damageListener&&(effects[i].key==armor_effect_profiles::damageKey(4)||
                        effects[i].key==armor_effect_profiles::damageKey(5)))return native;
    const auto& extra=attributes[i][choice-1];
    if(!native){
        if(hfecapture::researchEnabled.load())armor_effect_profiles::count(evidence.supplied);
        return &attributes[i][choice-1];
    }
    Attribute row{};
    if(api->read(reinterpret_cast<uintptr_t>(native),&row,sizeof row)==0){
        if(auto* combined=armorComposition.resolve(row,extra)){
            if(hfecapture::researchEnabled.load())armor_effect_profiles::count(evidence.composed);
            return combined;
        }
    }
    if(hfecapture::researchEnabled.load())armor_effect_profiles::count(evidence.native);
    if(hfecapture::researchEnabled.load())armor_effect_profiles::count(evidence.composeUnavailable);
    return native;
}
void* attribute(uint32_t entity,uint32_t key,uint32_t flags)
{
    void* native=nextAttribute(entity,key,flags);
    if(!entity||entity!=active.load()||(flags!=1&&flags!=3))return native;
    for(size_t i=0;i<std::size(effects);i++)if(effects[i].key==key){
        const unsigned choice=selected[i].load();
        if(key==armor_effect_profiles::deathDelayKey){
            // Retiming only. Never supply a missing package or synthesize an explosion.
            if(!native||flags!=1)return native;
            std::lock_guard<std::mutex> lock(armorProfileGuard);
            if(!activeArmorName||activeKitPassive!=17||activeAppliedPassive!=17)return native;
            const unsigned delay=choice?choice:activeArmorProfile[i];
            if(!delay)return native;
            for(const auto& kit:kitNames)if(kit.id==activeArmorName&&armor_effect_profiles::integratedKit(kit.name)){
                Attribute row{};
                if(api->read(reinterpret_cast<uintptr_t>(native),&row,sizeof row)||row.key!=key||row.op!=3)return native;
                if(hfecapture::researchEnabled.load())armor_effect_profiles::count(armorEvidence[i].supplied);
                return &attributes[i][delay-1];
            }
            return native;
        }
        if(choice){
            armorAttribute(i,native,true);
            return native?native:&attributes[i][choice-1];
        }
        return armorAttribute(i,native,false);
    }
    return native;
}
} // namespace: public runtime adapters below must have external linkage.
bool read_movement_value(const char* target,const char* key,MovementReadback& out){
    out={};
    if(!target||!key||std::strcmp(target,"Helldiver"))return false;
    const Field* field=nullptr;const char* component="AvatarComponentData";
    for(const auto& f:moveFields)if(!std::strcmp(f.key,key)){field=&f;break;}
    if(!field){component="DrownableComponentData";for(const auto& f:waterFields)if(!std::strcmp(f.key,key)){field=&f;break;}}
    if(!field){component="HitReactComponentData";for(const auto& f:hitFields)if(!std::strcmp(f.key,key)){field=&f;break;}}
    if(!field){component="SensorDangerComponentData";for(const auto& f:dangerFields)if(!std::strcmp(f.key,key)){field=&f;break;}}
    if(!field)return false;
    {std::lock_guard<std::mutex> lock(movementReadbackMutex);auto it=movementReadback.find(key);if(it!=movementReadback.end())out=it->second;}
    if(!std::strcmp(component,"HitReactComponentData") && api && api->build_id() &&
       !std::strcmp(api->build_id(),"25480438"))
        out.referenceKnown=hfe::hitReactionReference(key,out.reference);
    // SDK 17 identifies a genuine game base by a null base-mod pointer.
    if(api && owner && api->version>=17 && hfe::movementLiveMapped(api->version,component)){
        auto type=field->kind==Byte?HF_TYPE_U8:field->kind==Integer?HF_TYPE_U32:HF_TYPE_F32;
        HfField k{component,25480438,(uint16_t)field->offset,(uint16_t)(field->kind==Byte?1:4),(uint8_t)type,0};HfLiveValue live{};
        if(api->get_live(owner,diver,&k,&live) && live.now.type==type && std::isfinite(live.now.number)){
            double sign=field->kind==Depth?-1.0:1.0;
            // A non-avatar component observation describes its own record, not
            // the player's private avatar. Use it to corroborate the SDK base.
            if(component!=std::string("AvatarComponentData") && out.available){
                out.templateKnown=true;out.templateValue=out.current;
            }
            // A typed SDK read can expose a reaction template even when the
            // local resolver cannot prove a writable record. Do not call it active.
            if(!out.templateKnown && sign*live.now.number>=0){
                out.templateKnown=true;out.templateValue=sign*live.now.number;
            }
            if(live.base.type==type)
                hfe::movementStock(out,true,live.mod!=nullptr,sign*live.now.number,sign*live.base.number);
        }
    }
    return true;
}
// Independent readback of build-pinned passive rows. This is observation only:
// edits still use the SDK, and disagreement disables new writes.
bool readPassiveNumber(const char* component,uint64_t ref,unsigned offset,double& value){
    if(!api||!owner||!api->build_id()||std::strcmp(api->build_id(),"25480438")||ref>=PERK_IDS*16u)return false;
    const bool stat=!std::strcmp(component,"PassiveStat");
    if((!stat&&std::strcmp(component,"PassiveModifier"))||(!stat&&offset!=8)||(stat&&offset!=4&&offset!=8))return false;
    const unsigned id=unsigned(ref/16), index=unsigned(ref%16);
    for(const auto& entry:kPerkEntries){
        if(entry.id!=id)continue;
        if(index>=(stat?entry.stats:entry.modifiers))return false;
        auto* m=hf_global_CustomizationManager(owner);
        uint32_t slot=0,actualId=0,count=0;uintptr_t row=0,list=0;
        if(!m||m->passive_count!=PERK_COUNT||
           !read(uintptr_t(m)+PERK_INDEX+id*4,slot)||slot>=PERK_COUNT||
           !read(uintptr_t(m->passives)+8*slot,row)||!read(row,actualId)||actualId!=id||
           !read(row+(stat?0x28:0x18),count)||count!=(stat?entry.stats:entry.modifiers)||
           !read(row+(stat?0x20:0x10),list)||!list)return false;
        const uintptr_t at=list+index*(stat?12u:16u);
        const auto* expected=kPerkItems[entry.first+(stat?entry.modifiers:0)+index];
        uint32_t key=0,operation=0;float number=0;
        if(!read(at,key)||key!=expected[0]||
           (!stat&&(!read(at+4,operation)||operation!=expected[1]))||
           !read(at+offset,number)||!std::isfinite(number))return false;
        value=number;return true;
    }
    return false;
}
int basePassiveFor(const char* name){std::lock_guard<std::mutex> lock(kitBaseMutex);auto i=kitBase.find(name);return i==kitBase.end()?-1:(int)i->second;}
extern "C" void extended_config_init(HfMod* mod)
{
    owner=mod; api=HF_API(mod);damageListener=hf_on_damage_pre(mod,protectDiver,nullptr,0)==0; api->log(mod,"Expansion runtime 0.9.4 SDK %u",api->version); ammo_init(mod);
    waterWanted.fill(-1); dangerWanted.fill(-1); wanted.fill(-1); hitWanted.fill(-1);
    initializeAttributes();

}
extern "C" void extended_config_tick(HfMod* mod,uint32_t entity,HfAvatar* avatar)
{
    loadConfig(mod);
    HfSession session{}; api->session(mod,&session);
    bool enabled=entity && session.role==HF_SESSION_SOLO;
    soloBoosters=session.role==HF_SESSION_SOLO;
    active=enabled ? entity : 0;
    static int previous=-1;
    camera::requested=fpRequested.load();
    const int stage=!camera::requested ? 0 : !entity ? 1 : !enabled ? 2 : 3;
    if (stage!=previous) {
        const char* states[]={"off","waiting for avatar","waiting for solo","requested"};
        api->log(mod,"Expansion camera state %s",states[stage]);
        previous=stage;
    }
    static bool ratingRequested=false;
    if(enabled&&!ratingRequested&&(selected[0].load()||!armorProfiles.empty())){
        ratingRequested=true;
        if(hf_hook_PassiveValue(mod,armorValue,&nextPassiveValue,0))
            api->log(mod,"Kit armor rating callback unavailable.");
    }
    static bool passiveRequested=false;
    static uint64_t retryAt=0;
    if (enabled && !passiveRequested) {
        bool needed=!armorProfiles.empty();
        for (const auto& choice:selected) if (choice.load()) needed=true;
        if (needed && GetTickCount64()>=retryAt) {
            passiveRequested=hf_hook_EntityAttribute(mod,attribute,&nextAttribute,0)==0;
            if(!passiveRequested){
                retryAt=GetTickCount64()+10000;
                api->log(mod,"Extra passive lookup unavailable. Retrying in 10 seconds.");
            }
        }
    }
    updateBeacons(enabled);
    applyArmor(enabled);
    refreshArmorProfile(enabled);
    if(enabled&&hfecapture::researchEnabled.load())observeLimbs(mod,entity);
    if(enabled)reload_effects::install(mod);

    uint32_t stride=0;
    uintptr_t base=api->component_record("AvatarComponentData",diver,&stride);
    if (stride!=852) base=0;
    uintptr_t copy=reinterpret_cast<uintptr_t>(avatar);
    const auto slide=slideTuning(enabled);
    resolvedSlideSpeed=slide.speed;
    resolvedSlideDuration=slide.duration;
    apply(privateMove,copy!=base ? copy : 0,moveFields,wanted,enabled,slide,&sharedMove);
    apply(sharedMove,base,moveFields,wanted,enabled,slide);
    observeAvatarMovement(copy,base,enabled);
    static int waterSlot=-1,dangerSlot=-1,waterStatus=-1,dangerStatus=-1;
    updateComponent("DrownableComponentData",0x726A4F6B,64,0,waterFields,waterWanted,waterTrack,waterSlot,waterStatus,enabled,true);
    updateComponent("SensorDangerComponentData",0xC677F538,12,4,dangerFields,dangerWanted,dangerTrack,dangerSlot,dangerStatus,enabled,true);
    const bool suppress=enabled&&!knockbackEnabled.load();
    // Do not zero trigger thresholds: that would make small hits qualify.
    // Instead turn off the receiving reaction and zero the applied impulse scale.
    hitWanted.fill(-1);
    if(suppress)for(size_t i=0;i<std::size(hitFields);++i)
        if(hfe::suppressedReactionField(hitFields[i].key))hitWanted[i]=0;
    if(suppress||reaction.address){
        uintptr_t record=hitRecord();
        if(record)apply(reaction,record,hitFields,hitWanted,suppress);
        bool held=false,conflict=false,matched=record!=0;
        for(size_t i=0;i<std::size(hitFields);++i){
            held|=reaction.edits[i].held;conflict|=reaction.edits[i].conflict;
            if(suppress&&hfe::suppressedReactionField(hitFields[i].key)){
                uint32_t bits=0;
                if(!record||api->read(record+hitFields[i].offset,&bits,hitFields[i].kind==Byte?1:4)||bits!=0)matched=false;
            }
        }
        if(record&&!suppress&&!held)reaction.bind(0);
        int next=suppress?(conflict?3:matched?2:1):held?4:0;
        if(knockbackState.exchange(next)!=next){
            api->log(mod,"Knockback toggle status %d (0 normal, 1 unavailable, 2 matched, 3 conflict, 4 release pending)",next);
        }
    }else {
        int next=knockbackEnabled.load()?0:1;
        if(knockbackState.exchange(next)!=next)api->log(mod,"Knockback toggle status %d (waiting for solo avatar or normal)",next);
    }
}

void observeArmorHealth(uint32_t entity,uint32_t life,int hp,int maximum){
    if(!hfecapture::researchEnabled.load())return;
    std::lock_guard<std::mutex> lock(armorProfileGuard);
    if(hfecapture::researchEnabled.load())hitTrace.observe(entity,life,hp,maximum);
}
void resetArmorResearchInterval(){
    std::lock_guard<std::mutex> lock(armorProfileGuard);
    hitTrace.pending={};hitTrace.avatar=0;hitTrace.life=0;hitTrace.mixed=false;
}
void observeReloadItem(const HfWeaponEvent& item){
    std::lock_guard<std::mutex> lock(reload_effects::heldLock);
    reload_effects::held=item;
}
extern "C" void reload_assist(HfMod* mod,const HfWeaponEvent* item)
{
    static uint32_t previousEntity=0;
    static int previousRounds=-1;
    const bool eligible=item->avatar && item->avatar==active.load() &&
        item->entity && item->selection>=1 && item->selection<=2 && assistance[item->selection-1];
    if (!eligible) { previousEntity=0; previousRounds=-1; return; }
    auto rounds=hf_fn_MagazineRounds(mod);
    auto capacity=hf_fn_MagazineCapacity(mod);
    auto busy=hf_fn_WeaponReloadBusy(mod);
    auto can=hf_fn_CanReload(mod);
    auto start=hf_fn_StartReload(mod);
    auto mags=hf_global_WeaponManager(mod);
    auto reloads=hf_global_WeaponReloads(mod);
    if (!mags || !reloads || !rounds || !capacity || !busy || !can || !start) return;
    int count=rounds(mags,item->entity), limit=capacity(nullptr,item->entity);
    bool fired=previousEntity==item->entity && previousRounds>count;
    previousEntity=item->entity; previousRounds=count;
    if (!fired || limit<1 || limit>2047 || count<0 || count>=limit) return;
    static const int percent[]={0,0,10,25};
    if (count*100<=limit*percent[assistance[item->selection-1]] &&
        !busy(0,item->entity) && can(reloads,item->entity,0,0)) start(reloads,item->entity,0);
}

const char* cameraStatus(){
    static const char* const states[]={"Off","Waiting for a solo avatar","Camera API unavailable","Head node unavailable","Waiting for an eligible on-foot camera pose","First-person camera active","Native camera: unsupported mount, linked rig or distant view","First-person vehicle camera active","Third-person size adaptation active","Normal third-person framing"};
    return states[camera::status.load()];
}

// Diagnostic classification only: no player identifier or memory address.
unsigned armorPassiveSyncStatus(){return armorSyncStatus.load();}
static hfjson::Value armorObservationReport(const ArmorObservation& obs){
    hfjson::Value out;out.kind=hfjson::Value::Object;
    out.At("verified_carrier")=hfjson::Value::MakeBool(obs.kit!=0);
    if(obs.kitPassive!=UINT32_MAX)out.At("kit_passive")=hfjson::Value::MakeNumber(obs.kitPassive,true);
    if(obs.appliedPassive!=UINT32_MAX)out.At("applied_passive")=hfjson::Value::MakeNumber(obs.appliedPassive,true);
    for(const auto& kit:kitNames)if(kit.id==obs.kit){
        out.At("armor")=hfjson::Value::MakeString(kit.name);break;
    }
    auto& rows=out.At("effects");rows.kind=hfjson::Value::Array;
    for(size_t i=0;i<std::size(effects);++i)if(auto choice=obs.profile[i]){
        hfjson::Value row;row.kind=hfjson::Value::Object;
        row.At("key")=hfjson::Value::MakeString(armor_effect_profiles::key(effects[i].name));
        row.At("requested_value")=hfjson::Value::MakeNumber(effect_range::decode(effects[i],choice),false);
        row.At("fallback_returned")=hfjson::Value::MakeNumber(obs.counts[i].supplied,true);
        row.At("native_precedence")=hfjson::Value::MakeNumber(obs.counts[i].native,true);
        row.At("global_precedence")=hfjson::Value::MakeNumber(obs.counts[i].global,true);
        row.At("native_composed")=hfjson::Value::MakeNumber(obs.counts[i].composed,true);
        row.At("composition_unavailable")=hfjson::Value::MakeNumber(obs.counts[i].composeUnavailable,true);
        row.At("kit_rating_reads")=hfjson::Value::MakeNumber(obs.counts[i].ratingReads,true);
        row.At("scaled_damage_events")=hfjson::Value::MakeNumber(obs.counts[i].damageEvents,true);
        row.At("gameplay_verified")=hfjson::Value::MakeBool(false);
        rows.items.push_back(std::move(row));
    }
    return out;
}
hfjson::Value armorEffectReport(){
    std::lock_guard<std::mutex> lock(armorProfileGuard);
    auto out=armorObservationReport({activeArmorName,activeKitPassive,activeAppliedPassive,activeArmorProfile,armorEvidence});
    auto& limbs=out.At("limb_health_samples");
    limbs.kind=hfjson::Value::Array;
    for(const auto& sample:limbHistory){
        hfjson::Value row;row.kind=hfjson::Value::Object;
        for(const auto& kit:kitNames)if(kit.id==sample.kit){row.At("armor")=hfjson::Value::MakeString(kit.name);break;}
        row.At("source")=hfjson::Value::MakeString(!sample.slot?"default":sample.local?"helldiver":"kit");
        if(sample.slot)row.At("requested_multiplier")=hfjson::Value::MakeNumber(effect_range::decode(effects[8],sample.slot),false);
        constexpr const char* names[]={"head","chest","left_arm","right_arm","left_leg","right_leg"};
        for(unsigned i=0;i<sample.limbs.size();++i){
            auto& part=row.At(names[i]);part.kind=hfjson::Value::Object;
            part.At("hp")=hfjson::Value::MakeNumber(sample.limbs[i].health,true);
            part.At("maximum")=hfjson::Value::MakeNumber(sample.limbs[i].max_health,true);
            part.At("injured")=hfjson::Value::MakeBool(sample.limbs[i].injured!=0);
        }
        limbs.items.push_back(std::move(row));
    }
    out.At("armor_intervals_evicted")=hfjson::Value::MakeNumber(hitTrace.evicted,true);
    auto& samplesHp=out.At("armor_health_intervals");
    samplesHp.kind=hfjson::Value::Array;
    for(const auto& h:hitTrace.history){
        hfjson::Value row;row.kind=hfjson::Value::Object;
        for(const auto& kit:kitNames)if(kit.id==h.kit){row.At("armor")=hfjson::Value::MakeString(kit.name);break;}
        row.At("requested_extra_armor")=hfjson::Value::MakeNumber(h.slot?effect_range::decode(effects[0],h.slot):0,false);
        row.At("source")=hfjson::Value::MakeString(!h.slot?"default":h.local?"helldiver":"kit");
        row.At("damage_kind")=hfjson::Value::MakeNumber(h.kind,true);
        row.At("hits")=hfjson::Value::MakeNumber(h.hits,true);
        row.At("incoming")=hfjson::Value::MakeNumber(double(h.incoming),true);
        row.At("after_hfe_before_game_armor")=hfjson::Value::MakeNumber(double(h.submitted),true);
        row.At("hp_previous_sample")=hfjson::Value::MakeNumber(h.before,true);
        row.At("hp_next_sample")=hfjson::Value::MakeNumber(h.after,true);
        row.At("maximum_hp")=hfjson::Value::MakeNumber(h.maximum,true);
        samplesHp.items.push_back(std::move(row));
    }
    out.At("reload_hooks_ready")=hfjson::Value::MakeBool(reload_effects::ready.load());
    auto& reloads=out.At("reload_session_totals");
    reloads.kind=hfjson::Value::Array;
    for(unsigned slot=0;slot<3;++slot){
        const auto& e=reload_effects::evidence[slot];
        hfjson::Value row;row.kind=hfjson::Value::Object;
        row.At("selection")=hfjson::Value::MakeNumber(slot+1,true);
        row.At("requested_starts")=hfjson::Value::MakeNumber(e.starts,true);
        row.At("matched_abilities")=hfjson::Value::MakeNumber(e.matched,true);
        row.At("speed_changes")=hfjson::Value::MakeNumber(e.scaled,true);
        if(e.scaled){
            row.At("last_native_speed")=hfjson::Value::MakeNumber(e.lastInput,false);
            row.At("last_requested_speed")=hfjson::Value::MakeNumber(e.lastOutput,false);
        }
        reloads.items.push_back(std::move(row));
    }
    out.At("slide_speed_scale")=hfjson::Value::MakeNumber(resolvedSlideSpeed.load(),false);
    out.At("slide_duration_scale")=hfjson::Value::MakeNumber(resolvedSlideDuration.load(),false);
    auto& samples=out.At("slide_records");samples.kind=hfjson::Value::Array;
    {
        std::lock_guard<std::mutex> readbackLock(movementReadbackMutex);
        for(const auto& field:moveFields)if(field.offset>=208&&field.offset<=228){
            auto it=movementReadback.find(field.key);
            if(it==movementReadback.end())continue;
            const auto& sample=it->second;
            hfjson::Value row;row.kind=hfjson::Value::Object;
            row.At("key")=hfjson::Value::MakeString(field.key);
            if(sample.activeRecord)row.At("active")=hfjson::Value::MakeNumber(sample.current,false);
            if(sample.templateKnown)row.At("template")=hfjson::Value::MakeNumber(sample.templateValue,false);
            if(sample.baselineKnown)row.At("baseline")=hfjson::Value::MakeNumber(sample.baseline,false);
            samples.items.push_back(std::move(row));
        }
    }
    out.At("history_dropped")=hfjson::Value::MakeNumber(armorHistory.dropped,true);
    auto& history=out.At("history");history.kind=hfjson::Value::Array;
    for(const auto& item:armorHistory.records)history.items.push_back(armorObservationReport(item));
    return out;
}
bool godModeOn(){return godMode.load();}
void setGodMode(bool on){godMode=on;}
bool knockbackOn(){return knockbackEnabled.load();}
void setKnockback(bool on){knockbackEnabled=on;}
const char* knockbackStatus(){
    switch(knockbackState.load()){
        case 1:return "Waiting for a validated solo reaction record.";
        case 2:return "Suppression values matched; gameplay not yet verified.";
        case 3:return "Another change conflicts with reaction suppression.";
        case 4:return "Waiting to restore the original reaction values.";
        default:return "Normal game reactions; no HFE override.";
    }
}

void refreshCamera(HfMod* mod,uint32_t entity,bool sizeTracking){
    camera::sizeTracking=sizeTracking;
    camera::requested=fpRequested.load();
    camera::forward=eyeCentimeters.load()*.01f;
    camera::height=heightCentimeters.load()*.01f;
    camera::vehicleMask=vehicleViews.load();
    camera::alignBody=faceCamera.load();
    camera::tick(mod,entity);
}
