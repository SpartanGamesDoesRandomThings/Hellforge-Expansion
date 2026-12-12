// Kit layout from SHODAN's offline kit parser, checked against HellForge's kit type and name.
struct KitChoice { uint32_t id; const char* name; };
constexpr KitChoice kitNames[] = {
#include "kits.inc"
};
std::map<uint32_t, uint32_t> weights;
std::map<uint32_t, uint32_t> kitPassives;
// Only observed native kit identity; never a saved selection or user identifier.
static uint32_t observedArmorName=0,observedArmorId=0;
std::map<std::string,uint32_t> kitBase;
std::mutex kitBaseMutex;
constexpr uint32_t kitPassiveIds[] = {
#include "kit_passives.inc"
};
struct ArmorEdit { uint32_t kit, base, last; bool conflict; };
std::map<uintptr_t, ArmorEdit> armorEdits;
static constexpr uint32_t noArmorRequest=0xffffffffu;
static uint32_t armorSyncRequest=noArmorRequest;
static uint32_t armorSyncKit=0;
static std::atomic<unsigned> armorSyncStatus{0};
static bool packagePassive(uint32_t id){return id==17||id==19;}
static void releaseArmorSync(const HfPassives& pv){
    if(armorSyncRequest==noArmorRequest)return;
    // A different request is not ours. Preserve the second-slot request.
    if(pv.want_armor==armorSyncRequest&&!api->set_passives(owner,noArmorRequest,pv.want_second))return;
    armorSyncRequest=noArmorRequest;armorSyncKit=0;
}
static bool syncEquippedPassive(uint32_t kit,uint32_t current,uint32_t target,const HfPassives& pv){
    if(packagePassive(target)&&target!=current){armorSyncStatus=5;return false;}
    const bool ours=armorSyncKit==kit&&armorSyncRequest!=noArmorRequest&&pv.want_armor==armorSyncRequest;
    if(pv.want_armor!=noArmorRequest&&!ours){armorSyncStatus=4;return false;}
    if(pv.armor==target){armorSyncStatus=2;return true;}
    if(pv.armor!=current&&!ours){armorSyncStatus=4;return false;}
    if(!ours||armorSyncRequest!=target){
        if(!api->set_passives(owner,target,pv.want_second)){armorSyncStatus=3;return false;}
        armorSyncRequest=target;armorSyncKit=kit;
    }
    armorSyncStatus=1;
    return false;
}
void loadArmor(const hfjson::Value* group)
{
    weights.clear();
    kitPassives.clear();
    if (!group) return;
    for (const auto& kit : kitNames) {
        const auto* entry = group->Find(kit.name);
        double choice = entry ? entry->GetNumber("extended.armor.weight",0) : 0;
        double passive = entry ? entry->GetNumber("extended.armor.passive",0) : 0;
        // Legacy whole-passive slots are deliberately inert; never guess effect values from donor IDs.
        for (auto id : kitPassiveIds) if (passive == id) kitPassives[kit.id] = id;
        if (choice >= 1 && choice <= 3 && choice == std::floor(choice))
            weights[kit.id] = uint32_t(choice)-1;
    }
}
void updateKitField(uint32_t name, uintptr_t field, uint32_t value, const uint32_t* desired)
{
    auto old=armorEdits.find(field);
    if (old!=armorEdits.end() && old->second.kit!=name) {armorEdits.erase(old);old=armorEdits.end();}
    if (!desired) {
        if (old==armorEdits.end()) return;
        const auto e=old->second;
        if (!e.conflict && value==e.last && api->write_u32_if(owner,field,value,e.base)) return;
        armorEdits.erase(old); return;
    }
    if (old!=armorEdits.end() && (old->second.conflict || old->second.last!=value)) {
        old->second.conflict=true; return;
    }
    if (value==*desired || api->write_u32_if(owner,field,value,*desired)) return;
    if (old==armorEdits.end()) armorEdits.emplace(field,ArmorEdit{name,value,*desired,false});
    else old->second.last=*desired;
}
void applyArmor(bool solo)
{
    static uint64_t next = 0;
    if(!solo){observedArmorName=0;observedArmorId=0;}
    if(GetTickCount64()<next)return;
    observedArmorName=0;observedArmorId=0;
    unsigned equippedMatches=0;
    next = GetTickCount64()+1000;
    const auto manager = uintptr_t(hf_global_CustomizationManager(owner));
    uintptr_t table = 0;
    uint32_t count = 0;
    if (!manager || !read(manager,table) || !table || !read(manager+8,count) || !count || count>2048) return;
    uint32_t equipped=0,records=0;
    HfPassives pv{};
    // HellForge build 25480438: the single applied customization record is 68 bytes; armor kit id at +12.
    const bool readable=api->get_passives(owner,&pv)!=0;
    bool slotReadable=readable&&pv.players==1;
    if(slotReadable&&read(manager+0x8e8,records)&&records==1)read(manager+0x96c+12,equipped);
    // Restore our SDK request before an unrelated kit is handled.
    if(readable&&armorSyncRequest!=noArmorRequest&&(!solo||equipped!=armorSyncKit||
        pv.want_armor!=armorSyncRequest)){
        releaseArmorSync(pv);
        slotReadable=api->get_passives(owner,&pv)&&pv.players==1;
    }
    armorSyncStatus=0;
    std::map<std::string,uint32_t> observed;
    std::string wornName;uint32_t wornBase=UINT32_MAX;
    std::set<uintptr_t> visited;
    for (uint32_t i=0; i<count; ++i) {
        uintptr_t kit=0,bodies=0; uint32_t type=0,name=0,n=0;
        if (!read(table+i*8,kit) || !kit || !read(kit+40,type) || type || !read(kit+16,name)) continue;
        uint32_t kitId=0,base=0;
        if(read(kit,kitId)&&read(kit+28,base)&&base<42){
            auto prior=armorEdits.find(kit+28);
            for(const auto& named:kitNames)if(named.id==name){
                const uint32_t baseline=prior==armorEdits.end()?base:prior->second.base;
                auto item=observed.emplace(named.name,baseline);
                if(!item.second&&item.first->second!=baseline)item.first->second=UINT32_MAX;
                if(slotReadable&&equipped&&kitId==equipped&&pv.kit_armor==base){
                    wornName=named.name;wornBase=baseline;
                }
                break;
            }
            // Resolve a unique known armor carrier independently of the passive ID.
            if(solo && equipped && kitId==equipped){
                ++equippedMatches;
                for(const auto& named:kitNames)if(named.id==name){observedArmorName=name;observedArmorId=kitId;break;}
            }
        }
        auto wanted=weights.find(name);
        auto passive=kitPassives.find(name);
        // A reset or a different selection may arrive while the SDK is
        // applying a swap, before any kit edit exists to drive restoration.
        const bool cancelPending=slotReadable&&equipped==kitId&&armorSyncKit==kitId&&kitId&&
           (passive==kitPassives.end()||passive->second!=armorSyncRequest)&&
           !(passive==kitPassives.end()&&armorEdits.count(kit+28)&&
             armorEdits.at(kit+28).base==armorSyncRequest);
        if(cancelPending){
            releaseArmorSync(pv);
            armorSyncStatus=1;
            visited.insert(kit+28);
        }
        if (wanted==weights.end() && passive==kitPassives.end() && armorEdits.empty()) continue;
        // Passive identity has its own validation; weight-piece geometry is not
        // a prerequisite for changing a kit's existing passive field.
        if(passive!=kitPassives.end()||armorEdits.count(kit+28)){
            uint32_t current=0;
            if(kitId&&read(kit+28,current)&&current<42&&visited.insert(kit+28).second){
                auto prior=armorEdits.find(kit+28);
                const uint32_t* desired=solo&&passive!=kitPassives.end()?&passive->second:nullptr;
                const uint32_t target=desired?*desired:(prior!=armorEdits.end()?prior->second.base:current);
                bool ready=!packagePassive(target)||target==current||!desired;
                if(!ready)armorSyncStatus=5;
                if(ready&&solo&&(!slotReadable||!equipped)){
                    armorSyncStatus=3;ready=false;
                }
                // The SDK refuses a package passive until its original kit
                // supplies it. Restore only our own unchanged edit first.
                const bool restorePackage=!desired&&prior!=armorEdits.end()&&packagePassive(target)&&
                    prior->second.kit==name&&!prior->second.conflict&&prior->second.last==current;
                if(ready&&solo&&equipped==kitId&&restorePackage){
                    if(pv.want_armor!=noArmorRequest){armorSyncStatus=4;ready=false;}
                }else if(ready&&solo&&equipped==kitId){
                    // A kit write first makes the old applied value look like
                    // a foreign edit to the loader. Wait for the SDK to prove
                    // the slot matches before updating the kit definition.
                    ready=syncEquippedPassive(kitId,current,target,pv);
                }
                if(ready){
                    updateKitField(name,kit+28,current,desired);
                    uint32_t after=0;
                    if(equipped==kitId&&solo){
                        if(read(kit+28,after)&&after==target){
                            armorSyncStatus=pv.armor==target?2:5;
                            if(armorSyncKit==kitId)releaseArmorSync(pv);
                        }else armorSyncStatus=3;
                    }
                }
            }
        }
        if (!read(kit+48,bodies) || !bodies || !read(kit+56,n) || !n || n>8) continue;
        // Validate the complete kit before changing any piece.
        std::vector<std::pair<uintptr_t,uint32_t>> pieces;
        bool valid=true;
        for (uint32_t b=0; valid && b<n; ++b) {
            uintptr_t list=0; uint32_t len=0;
            valid=read(bodies+24*b+8,list) && read(bodies+24*b+16,len) && len<=64 && (!len || list);
            for (uint32_t p=0; valid && p<len; ++p) {
                uintptr_t field=list+p*112+16; uint32_t original;
                valid=read(field,original) && original<=2;
                if (valid) pieces.emplace_back(field,original);
            }
        }
        if (!valid) continue;
         for (auto [field,value] : pieces) {
            if (!visited.insert(field).second) continue;
            updateKitField(name, field, value, solo && wanted!=weights.end() ? &wanted->second : nullptr);
        }
    }
    if(equippedMatches!=1){observedArmorName=0;observedArmorId=0;}
    if(equippedMatches==1&&!wornName.empty())observed[wornName]=wornBase;
    for(auto i=observed.begin();i!=observed.end();){
        if(i->second==UINT32_MAX)i=observed.erase(i);else ++i;
    }
    {std::lock_guard<std::mutex> lock(kitBaseMutex);kitBase.swap(observed);}
    for (auto it=armorEdits.begin(); it!=armorEdits.end();)
        if (!visited.count(it->first)) it=armorEdits.erase(it); else ++it;
}

// Recheck the live applied carrier every tick, even between catalog scans.
// Fail closed during equip transitions; no native commit or cache writes.
static uint32_t verifiedArmorName(bool solo){
    if(!solo||!observedArmorId||!observedArmorName)return 0;
    HfPassives p{};uint32_t records=0,id=0;
    const auto manager=uintptr_t(hf_global_CustomizationManager(owner));
    if(!manager||!api->get_passives(owner,&p)||p.players!=1||
       !read(manager+0x8e8,records)||records!=1||
       !read(manager+0x96c+12,id)||id!=observedArmorId)return 0;
    return observedArmorName;
}
