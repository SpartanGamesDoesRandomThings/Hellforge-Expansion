#pragma once
#include "catalog.h"
#include "hellforge_mod.h"
namespace stoker_fuel {
// Shodan's weapon list identifies the separate underbarrel entity; its magazine
// constructor uses component 5 offsets 136/140/144/148 (u32). Use HFE's existing
// Torcher schema and conservative bounds, but never copy that weapon's identity/defaults.
inline bool add(catalog::Catalog& c){
    const std::string target="SMG/FLAM-34 Stoker / underbarrel";
    auto* handling=c.Entry("weapons",target,"weapon.ergonomics");
    if(!handling || handling->component!="WeaponDataComponentData" ||
       handling->ref!=UINT64_C(0x992B6F65A5BAB53D) || !handling->object)return false;
    auto* stoker=handling->object;
    struct Spec {const char* key;const char* label;unsigned offset;};
    const Spec fields[]={{"weapon.capacity","Fuel capacity",136},
        {"magazine.starting_magazines","Starting fuel magazines",140},
        {"magazine.magazines_from_supply","Fuel magazines from supply",144},
        {"magazine.spare_magazines","Spare fuel magazines",148}};
    catalog::Part* ammo=nullptr;
    for(auto& group:stoker->page)if(group.title=="Ammunition")
        for(auto& part:group.parts)if(part.title=="Underbarrel · Ammunition")ammo=&part;
    if(!ammo)return false;
    // Validate every mapping before making changes; do not create a half-mapped feed.
    for(const auto& spec:fields){
        auto* old=c.Entry("weapons",target,spec.key);
        if(!old && spec.offset==136)old=c.Entry("weapons",target,"magazine.capacity");
        auto* model=old?old:c.Entry("weapons","FLAM-66 Torcher",spec.key);
        if(!model || model->component!="WeaponMagazineComponentData" ||
           model->type!=HF_TYPE_U32 || model->offset!=spec.offset ||
           (old && (old->ref!=handling->ref || old->object!=stoker)))return false;
    }
    for(const auto& spec:fields){
        if(c.Entry("weapons",target,spec.key) ||
           (spec.offset==136 && c.Entry("weapons",target,"magazine.capacity")))continue;
        const auto* model=c.Entry("weapons","FLAM-66 Torcher",spec.key);
        c.rows.push_back(*model);auto& row=c.rows.back();
        row.object=stoker;row.target=target;row.ref=handling->ref;
        row.label=spec.label;
        row.note="Separate underbarrel flamer fuel feed, not the SMG magazine. Candidate mapping; live value and reset must be verified in game. Re-equip or respawn.";
        row.hasMin=true;row.min=spec.offset==136?1:0;
        row.hasMax=true;row.max=spec.offset==136?2047:31;
        row.link="component:WeaponMagazineComponentData:992B6F65A5BAB53D:"+std::to_string(spec.offset);
        row.hd2r.clear();row.hd2rAs.clear();row.also.clear();row.alsoIf.clear();row.alsoAmmo.clear();
        row.hasBase=false;row.base=0;row.verified=false;row.unverified=true;row.shared=false;
        ammo->rows.push_back(&row);stoker->rows.push_back(&row);
        c.byLink[row.link].push_back(&row);
        c.byEntry[row.category+'\t'+row.target+'\t'+row.key]=&row;
    }
    return true;
}
}
