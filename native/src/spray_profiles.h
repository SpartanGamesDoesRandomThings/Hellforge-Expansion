#pragma once
#include "catalog.h"
#include "hellforge_mod.h"
#include <algorithm>
#include <array>
#include <iterator>

namespace spray_profiles {
// SDK build 25480438: SprayWeaponComponentData.damage (+200) is a DamageInfo
// reference, NOT a ProjectileSettings id. Player sprays have projectile=0.
// Keep donor identity separate from the destination's entity/resource.
struct Donor { const char* target; const char* damageKey; uint32_t damage; const char* label; };
inline constexpr std::array<Donor,5> donors{{
    {"FLAM-66 Torcher","damage.standard_damage",15,"Torcher (flame)"},
    {"P-72 Crisper","damage.standard_damage",16,"Crisper / Stoker (flame)"},
    {"SMG/FLAM-34 Stoker / underbarrel","damage.standard_damage",16,"Crisper / Stoker (flame)"},
    {"FLAM-40 Flamethrower","damage.primary.standard_damage",14,"FLAM-40 (flame)"},
    {"TX-41 Sterilizer","damage.primary.standard_damage",28,"Sterilizer (gas damage)"}
}};
inline constexpr const char* referenceKey="spray.damage_profile";
inline constexpr const char* countKey="extended.spray.slots";
inline constexpr int maxSlots=3;
inline constexpr int defaultSlots=0;
inline constexpr const char* slotKeys[]={"extended.spray.slot_1","extended.spray.slot_2","extended.spray.slot_3"};
inline constexpr const char* component="SprayWeaponComponentData";
inline constexpr unsigned damageOffset=200;
inline int slotNumber(const std::string& key){
    for(int i=0;i<maxSlots;++i)if(key==slotKeys[i])return i+1;
    return 0;
}
inline bool isSlot(const std::string& key){return slotNumber(key)!=0;}
inline bool validSlotCount(double count){
    return count>=0 && count<=maxSlots && count==static_cast<int>(count);
}
inline bool visibleSlot(const std::string& key,int count){
    const int slot=slotNumber(key);
    return !slot || slot<=std::clamp(count,0,maxSlots);
}
inline bool validProfile(double value){
    return std::any_of(donors.begin(),donors.end(),[&](const Donor& d){return value==d.damage;});
}
inline const catalog::Row* damageRow(const catalog::Catalog& c,const Donor& d){
    auto* r=c.Entry("weapons",d.target,d.damageKey);
    return r&&r->component=="DamageInfo"&&r->ref==d.damage&&r->offset==4?r:nullptr;
}
inline std::vector<catalog::Row::Option> options(const catalog::Catalog& c){
    std::vector<catalog::Row::Option> out;
    for(const auto& d:donors){
        if(!damageRow(c,d))continue;
        if(std::none_of(out.begin(),out.end(),[&](const auto& o){return o.value==d.damage;}))
            out.push_back({double(d.damage),d.label});
    }
    return out;
}
inline bool add(catalog::Catalog& c,const Donor& d){
    if(c.Entry("weapons",d.target,referenceKey))return true;
    auto* damage=damageRow(c,d);
    auto* handling=c.Entry("weapons",d.target,"weapon.ergonomics");
    if(!damage||!handling||handling->object!=damage->object||
       handling->component!="WeaponDataComponentData"||!handling->ref)return false;
    auto* obj=damage->object;
    if(!obj||(obj->category!="primary"&&obj->category!="secondary"))return false;
    auto list=options(c);
    if(list.empty())return false;
    // Locate the actual ammunition part, not the parent SMG's magazine.
    const bool underbarrel=std::string(d.target).find(" / underbarrel")!=std::string::npos;
    for(auto& group:obj->page)if(group.title=="Ammunition")
        for(auto& part:group.parts)if(part.title==(underbarrel?"Underbarrel · Ammunition":"Ammunition")){
            c.rows.emplace_back();auto& row=c.rows.back();
            row.object=obj;row.label="Factory spray damage profile (override)";row.category="weapons";
            row.target=d.target;row.key=referenceKey;row.component=component;row.ref=handling->ref;
            row.offset=damageOffset;row.type=HF_TYPE_U32;row.applies="respawn";
            row.hasMin=true;row.min=1;row.hasMax=true;row.max=UINT32_MAX;
            row.options=std::move(list);row.unverified=true;row.shared=false;
            row.note="Explicit factory damage-reference override, not a selectable ammunition mode. Does not replace particles, sound, range or firing mechanism. Apply and re-equip if needed; Reset releases this override.";
            row.link=std::string("component:")+component+":"+std::to_string(row.ref)+":"+std::to_string(row.offset);
            part.rows.push_back(&row);obj->rows.push_back(&row);
            c.byEntry[row.category+'\t'+row.target+'\t'+row.key]=&row;
            c.byLink[row.link].push_back(&row);
            return true;
        }
    return false;
}
// Resolve a saved stream profile to its own typed factory-reference row.
// Read-only catalog validation; saving a slot never writes this record.
// Never resolve a parent SMG projectile field or arbitrary numeric damage id.
inline const catalog::Row* profileTarget(const catalog::Catalog& c,const std::string& target,double profile){
    if(!validProfile(profile))return nullptr;
    const auto* r=c.Entry("weapons",target,referenceKey);
    if(!r||r->component!=component||r->offset!=damageOffset||r->type!=HF_TYPE_U32||
       !r->ref||r->shared||r->applies!="respawn"||!r->OptionOf(profile))return nullptr;
    const auto* handling=c.Entry("weapons",target,"weapon.ergonomics");
    if(!handling||handling->ref!=r->ref||handling->object!=r->object||
       handling->component!="WeaponDataComponentData")return nullptr;
    return r;
}
inline unsigned addStandard(catalog::Catalog& c){
    unsigned count=0;
    for(size_t i=0;i<3;++i)if(add(c,donors[i]))++count;
    return count;
}
}
