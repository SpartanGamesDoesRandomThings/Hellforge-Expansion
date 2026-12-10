// SPDX-License-Identifier: GPL-3.0-only
// SHODAN 4.6 record editor controls, adapted to HFE SDK 25480438.
// Upstream: src/stat_editor_offline.lua, MOD.records.rows, KINDS[T_DAMAGE],
// MOD.records.shrapnel_rows; source commit 1072b9b8e8263508f700349fd1e209f51bc4275a.
// Only SDK-named scalar fields are enabled on this SDK version.
// No guessed bytes, new record IDs, or duplicate controls.
#pragma once
#include "catalog.h"
#include "hellforge_mod.h"
#include <algorithm>
#include <string>
namespace shodan_record_controls {
struct Control {
    const char* component; unsigned offset,type;
    const char* key; const char* label; const char* section;
    double maximum; const char* unit; const char* pick;
};
inline constexpr Control controls[]={
    {"ProjectileSettings",28,HF_TYPE_U32,"pellets","Projectiles per shot","Projectile",200,"/shot",""},
    {"ProjectileSettings",32,HF_TYPE_F32,"velocity","Velocity (m/s)","Projectile",100000,"m/s",""},
    {"ProjectileSettings",36,HF_TYPE_F32,"mass","Mass","Projectile",10000,"",""},
    {"ProjectileSettings",40,HF_TYPE_F32,"drag","Drag factor","Projectile",100,"",""},
    {"ProjectileSettings",44,HF_TYPE_F32,"gravity","Gravity factor","Projectile",100,"",""},
    {"ProjectileSettings",52,HF_TYPE_F32,"lifetime","Lifetime (s)","Projectile",1000,"s",""},
    {"ProjectileSettings",64,HF_TYPE_F32,"pen_slowdown","Penetration slowdown","Projectile",100,"",""},
    {"ProjectileSettings",144,HF_TYPE_U32,"impact_explosion","Impact explosion (id)","Explosion id",100000,"","explosion"},
    {"ProjectileSettings",156,HF_TYPE_U32,"expiry_explosion","Expiry explosion (id)","Explosion id",100000,"","explosion"},
    {"ProjectileSettings",160,HF_TYPE_F32,"arming","Arming distance (m)","Explosion id",200,"m",""},
    {"ProjectileSettings",176,HF_TYPE_U32,"max_ricochets","Max bounces","Bounce",100,"",""},
    {"ProjectileSettings",180,HF_TYPE_F32,"ricochet_angle","Bounce angle (deg)","Bounce",360,"deg",""},
    {"ProjectileSettings",184,HF_TYPE_F32,"ricochet_speed","Bounce speed (m/s)","Bounce",100000,"m/s",""},
    {"ExplosionSettings",16,HF_TYPE_F32,"inner","Inner radius (m)","Radius",200,"m",""},
    {"ExplosionSettings",20,HF_TYPE_F32,"outer","Outer radius (m)","Radius",200,"m",""},
    {"ExplosionSettings",24,HF_TYPE_F32,"shockwave","Shockwave radius (m)","Radius",200,"m",""},
    {"ExplosionSettings",80,HF_TYPE_U32,"shrapnel_count","Shrapnel pieces","Shrapnel",500,"",""},
    {"StatusEffectSettings",40,HF_TYPE_F32,"duration","Duration (s)","Status",600,"s",""},
    {"DamageInfo",4,HF_TYPE_I32,"damage","Damage","Damage",100000,"",""},
    {"DamageInfo",8,HF_TYPE_I32,"durable","Durable damage","Damage",100000,"",""},
    {"DamageInfo",12,HF_TYPE_U32,"ap_direct","Armor pen. (direct)","Damage",10,"",""},
    {"DamageInfo",16,HF_TYPE_U32,"ap_slight","Armor pen. (slight angle)","Damage",10,"",""},
    {"DamageInfo",20,HF_TYPE_U32,"ap_large","Armor pen. (large angle)","Damage",10,"",""},
    {"DamageInfo",24,HF_TYPE_U32,"ap_extreme","Armor pen. (extreme angle)","Damage",10,"",""},
    {"DamageInfo",28,HF_TYPE_U32,"demolition","Demolition force","Damage",10000,"",""},
    {"DamageInfo",32,HF_TYPE_U32,"stagger","Stagger force","Damage",10000,"",""},
    {"DamageInfo",36,HF_TYPE_U32,"push","Push force","Damage",10000,"",""},
};
inline const char* componentFor(const std::string& category){
    if(category=="projectiles")return "ProjectileSettings";
    if(category=="explosions")return "ExplosionSettings";
    if(category=="statuses")return "StatusEffectSettings";
    if(category=="damage")return "DamageInfo";
    return nullptr;
}
inline unsigned fill(catalog::Catalog& cat){
    if(cat.build!="25480438")return 0;
    unsigned added=0;
    for(auto& ptr:cat.objects){
        auto& obj=*ptr;
        const char* component=componentFor(obj.category);
        if(!component||obj.id.rfind(obj.category+"/",0)!=0)continue;
        // Only extend existing native record pages, not IDs copied from another game build.
        const catalog::Row* anchor=nullptr;
        for(auto* row:obj.rows)if(row->component==component&&row->ref){
            if(anchor&&anchor->ref!=row->ref){anchor=nullptr;break;}
            anchor=row;
        }
        if(!anchor)continue;
        const auto ref=anchor->ref;
        for(const auto& c:controls){
            if(std::string(component)!=c.component)continue;
            if(std::any_of(obj.rows.begin(),obj.rows.end(),[&](const auto* row){
                return row->component==c.component&&row->ref==ref&&row->offset==c.offset;
            }))continue;
            if(*c.pick){
                auto choices=cat.references.find(c.pick);
                if(choices==cat.references.end()||choices->second.empty())continue;
            }
            catalog::Row row;
            // Reuse the native address's canonical link/notes where another page already holds it.
            if(auto existing=cat.Setting(c.component,ref,(uint16_t)c.offset))row=*existing;
            row.object=&obj;
            row.category=anchor->category;row.target=anchor->target;
            row.key=std::string("shodan.record.")+c.key;
            row.label=c.label;row.component=c.component;row.ref=ref;row.offset=c.offset;row.type=c.type;
            row.hasMin=row.hasMax=true;row.min=0;row.max=c.maximum;row.unit=c.unit;
            row.applies="now";row.shared=true;row.unverified=true;
            row.choice.clear();row.options.clear();row.pick=c.pick;row.code=false;row.toggle=false;
            row.hd2r.clear();row.hd2rAs.clear();row.statKind.clear();row.statComponent.clear();
            row.slot=0;row.slots.clear();row.fires.clear();row.mountSlot.clear();row.exclude.clear();
            if(row.link.empty())row.link=row.component+"::"+std::to_string(ref)+":"+std::to_string(c.offset);
            if(row.note.empty())row.note="SHODAN record editor control. Shared record: affects users of this record. Requires native readback.";
            const auto entry=row.category+'\t'+row.target+'\t'+row.key;
            if(cat.byEntry.count(entry))continue;
            cat.rows.push_back(std::move(row));auto* addedRow=&cat.rows.back();
            obj.rows.push_back(addedRow);
            cat.byEntry.emplace(entry,addedRow);
            cat.byLink[addedRow->link].push_back(addedRow);
            cat.bySetting.emplace(addedRow->component+'\t'+std::to_string(ref)+'\t'+std::to_string(c.offset),addedRow);
            auto category=std::find_if(obj.page.begin(),obj.page.end(),[&](const auto& group){return group.title==c.section;});
            if(category==obj.page.end()){
                obj.page.push_back(catalog::Category{c.section,obj.id+"|shodan|"+c.section,"",false,false,{}});
                category=std::prev(obj.page.end());
            }
            auto part=std::find_if(category->parts.begin(),category->parts.end(),[&](const auto& p){return p.title==c.section;});
            if(part==category->parts.end()){
                category->parts.push_back(catalog::Part{c.section,obj.id+"|shodan|"+c.section+"|rows","",false,{}});
                part=std::prev(category->parts.end());
            }
            part->rows.push_back(addedRow);++added;
        }
    }
    return added;
}
}
