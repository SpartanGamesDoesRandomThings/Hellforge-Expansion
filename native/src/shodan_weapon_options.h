// SPDX-License-Identifier: GPL-3.0-only
// SHODAN Offline 4.6.0: resolve_gun, MOD.holster, MOD.spin_rows, MOD.tweaks.collect.
// Source commit 1072b9b8e8263508f700349fd1e209f51bc4275a.
// HFE SDK 25480438. Never add a duplicate existing field address.
#pragma once
#include "catalog.h"
#include "hellforge_mod.h"
#include "shodan_metadata.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <iterator>
#include <set>
namespace shodan_weapon_options {
constexpr unsigned build=25480438;
constexpr uint32_t back=0xEC864C61u,hip=0xCCF501C7u;
using Legacy=std::function<bool(const char*,uint64_t,unsigned)>;
using Probe=std::function<bool(const char*,uint64_t,unsigned,unsigned,double&)>;
inline bool grip(const catalog::Row& r){
    return r.key=="shodan.weapon.one_handed" && r.component=="EquipmentComponentData" &&
           r.ref && r.offset==196 && r.type==HF_TYPE_U8 && r.toggle;
}
inline bool boolValue(double v){return v==0||v==1;}
inline bool validNoise(double v){return v==0||v==6||v==7||v==8||v==9||v==10||v==14||v==15;}
inline double noiseFor(double flag,double noise,double requested){
    return requested==1?(noise==0?0:10):(flag==1?7:noise);
}
inline bool exists(const catalog::Object& o,const Legacy& legacy,const char* c,uint64_t id,unsigned off){
    return (legacy&&legacy(c,id,off))||std::any_of(o.rows.begin(),o.rows.end(),[&](const auto* row){return row->component==c&&row->ref==id&&row->offset==off;});
}
inline unsigned fill(catalog::Catalog& cat,const Legacy& legacy={},const Probe& probe={}){
    if(cat.build!="25480438")return 0;
    unsigned added=0;
    for(auto& ptr:cat.objects){
        auto& obj=*ptr;
        if(obj.id.rfind("mod/",0)==0||!(obj.category=="primary"||obj.category=="secondary"||obj.category=="support"||obj.category=="throwables"))continue;
        const catalog::Row* root=nullptr;
        std::set<uint64_t> candidates,sourceCandidates;
        for(const auto* row:obj.rows){
            if(!row->ref||row->target!=obj.name)continue;
            if(row->component!="WeaponDataComponentData"&&row->component!="EquipmentComponentData"&&
               row->component!="ProjectileWeaponComponentData"&&row->component!="MeleeWeaponComponentData"&&
               row->component!="AbilityWeaponComponentData"&&row->component!="ArcWeaponComponentData"&&
               row->component!="BeamWeaponComponentData"&&row->component!="SprayWeaponComponentData")continue;
            candidates.insert(row->ref);
            const auto* source=shodan_metadata::find(shodan_metadata::weapons,row->ref);
            if(source&&std::string(source->group)!="Stratagems")sourceCandidates.insert(row->ref);
        }
        // The support shovel has an empty page in this catalog. Only attach its grip
        // when the SDK confirms the exact SHODAN equipment entity and a boolean base.
        bool pickup=false;
        if(obj.id=="weapons/CQC-72 Entrenchment Tool"&&obj.category=="support"&&obj.rows.empty()&&probe){
            constexpr uint64_t shovel=0xE85E623F93F96FB3ULL;
            const auto* source=shodan_metadata::find(shodan_metadata::weapons,shovel);
            double original=0;
            if(source&&source->name==obj.name&&probe("EquipmentComponentData",shovel,196,HF_TYPE_U8,original)&&boolValue(original)){
                pickup=true;
                candidates.insert(shovel);
            }
        }
        const auto& ids=sourceCandidates.empty()?candidates:sourceCandidates;
        if(ids.size()!=1)continue;
        const auto id=*ids.begin();
        for(const auto* row:obj.rows)if(row->ref==id&&row->target==obj.name){root=row;break;}
        if(!root&&!pickup)continue;
        auto add=[&](const char* c,unsigned off,unsigned type,const char* key,const char* label,
                     const char* section,double lo,double hi,const char* note,const char* choice="",
                     std::vector<catalog::Row::Option> options={}){
            if(exists(obj,legacy,c,id,off))return;
            catalog::Row row;
            row.object=&obj;row.category=pickup?"weapons":root->category;row.target=obj.name;
            row.key=std::string("shodan.weapon.")+key;row.label=label;row.component=c;row.ref=id;
            row.offset=off;row.type=type;row.hasMin=row.hasMax=true;row.min=lo;row.max=hi;
            row.toggle=type==HF_TYPE_U8&&lo==0&&hi==1;row.applies="respawn";row.unverified=true;
            row.note=note;row.choice=choice;row.options=std::move(options);
            row.link=row.component+"::"+std::to_string(id)+":"+std::to_string(off);
            const auto identity=row.category+'\t'+row.target+'\t'+row.key;
            if(cat.byEntry.count(identity))return;
            cat.rows.push_back(std::move(row));auto* stored=&cat.rows.back();
            obj.rows.push_back(stored);cat.byEntry.emplace(identity,stored);cat.byLink[stored->link].push_back(stored);
            auto group=std::find_if(obj.page.begin(),obj.page.end(),[&](const auto& p){return p.title==section;});
            if(group==obj.page.end()){
                obj.page.push_back(catalog::Category{section,obj.id+"|shodan|"+section,"",false,false,{}});
                group=std::prev(obj.page.end());
            }
            auto part=std::find_if(group->parts.begin(),group->parts.end(),[&](const auto& p){return p.title==section;});
            if(part==group->parts.end()){
                group->parts.push_back(catalog::Part{section,obj.id+"|shodan|"+section+"|rows","",false,{}});
                part=std::prev(group->parts.end());
            }
            part->rows.push_back(stored);++added;
        };
        const char* equipment="EquipmentComponentData",*handling="WeaponDataComponentData";
        add(equipment,196,HF_TYPE_U8,"one_handed","One-handed","Handling",0,1,
            "Yes requests one-handed use for this weapon. No requests two hands. Reset releases your override. Apply in solo play on the ship or in a mission. No held weapon is required. If the record is missing, the pending choice waits for it to load. Discard cancels. Re-equip or respawn after it applies. Hip-fire animations can break on two-handed weapons.");
        if(pickup)continue;
        double base=0;
        if(probe&&probe(handling,id,387,HF_TYPE_U8,base)&&base==1)
            add(handling,387,HF_TYPE_U8,"stationary","Stops you while firing","Handling",0,1,
                "Disable to allow movement while firing on weapons that normally stop you. Re-equip or respawn.");
        if(probe&&probe(handling,id,400,HF_TYPE_U32,base)&&base==3)
            add(handling,400,HF_TYPE_U32,"sniper_crosshair","Third-person sniper crosshair","Handling",0,3,
                "Show a crosshair in third person when aiming. Reset restores the original reticle.","",
                {{0,"Show crosshair"},{3,"Factory sniper reticle"}});
        bool holsterFree=true;
        for(unsigned off=28;off<=52;off+=4)if(exists(obj,legacy,equipment,id,off))holsterFree=false;
        if(holsterFree&&probe&&probe(equipment,id,28,HF_TYPE_U32,base)&&base==back)
            add(equipment,28,HF_TYPE_U32,"holster","Holster position","Loadout",hip,back,
                "Back restores the original node and offsets. Hip uses the pistol node and no offsets.",
                "shodan_holster",{{double(back),"Back"},{double(hip),"Hip"}});
        double flag=0,noise=0;
        if(!exists(obj,legacy,handling,id,112)&&!exists(obj,legacy,handling,id,132)&&probe&&
           probe(handling,id,112,HF_TYPE_U8,flag)&&boolValue(flag)&&probe(handling,id,132,HF_TYPE_U32,noise)&&validNoise(noise))
            add(handling,112,HF_TYPE_U8,"suppressed","Suppressed","Handling",0,1,
                "Uses the game's suppressed-gun noise template. No suppressor model; same firing sound.","shodan_suppressed");
        if(probe&&probe("WeaponWindUpComponentData",id,0,HF_TYPE_F32,base)&&base>=0&&base<=3600)
            add("WeaponWindUpComponentData",0,HF_TYPE_F32,"spin_up","Wind-up time (s)","Wind-up",0.01,60,"Time to wind up before firing.");
        if(probe&&probe("WeaponWindUpComponentData",id,4,HF_TYPE_F32,base)&&base>=0&&base<=3600)
            add("WeaponWindUpComponentData",4,HF_TYPE_F32,"spin_down","Wind-down time (s)","Wind-up",0.01,60,"Time to wind down after firing.");
    }
    return added;
}
inline bool isSource(const catalog::Row& row){return row.key.rfind("shodan.weapon.",0)==0;}
inline HfField field(const char* c,unsigned off,unsigned type){
    return HfField{c,build,(uint16_t)off,(uint16_t)(type==HF_TYPE_U8?1:4),type,0};
}
}
