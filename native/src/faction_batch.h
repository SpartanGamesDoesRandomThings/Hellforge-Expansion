#pragma once
#include "catalog.h"
#include <cmath>
#include <set>
namespace faction_batch {
enum Metric { Spawn, Groups, Damage, Standard, Durable, Health, Speed, Count };
inline const char* title(Metric m){
    static const char* const labels[]={"Spawn weights","Group weights","Both damage types","Standard damage","Durable damage","Health","Movement speed"};
    return labels[m];
}
inline const char* name(const std::string& faction){
    if(faction=="terminids")return "Terminids";
    if(faction=="automatons")return "Automatons";
    if(faction=="illuminate")return "Illuminate";
    if(faction=="super_earth")return "SEAF";
    if(faction=="unassigned")return "Unassigned";
    return "";
}
inline bool matches(const catalog::Row& r,const std::string& faction,Metric m){
    if(!r.object)return false;
    if(faction=="unassigned"){
        if(!r.object->faction.empty()||m!=Spawn)return false;
    }else if(r.object->faction!=faction)return false;
    if(!*name(faction)||!r.Live()||r.link.empty()||
       !r.choice.empty()||!r.pick.empty()||r.toggle||r.code||r.Valued()||r.object->id.rfind("mod/",0)==0)return false;
    const auto& category=r.object->category;
    if(m==Spawn)return category=="rosters" && (r.component=="EnemyRoster"||r.component=="EnemyRosterLevel11") &&
        r.difficulty>=1&&r.difficulty<=11&&r.key=="spawn.weight_"+std::to_string(r.difficulty);
    if(m==Groups)return category=="compositions"&&r.component=="EnemyComposition"&&r.key=="composition.weight";
    if(category!=faction)return false;
    if(m==Health)return r.component=="HealthComponentData"&&r.offset==0&&r.key=="entity::entity.health";
    if(m==Speed)return r.component=="AiEnemyComponentData"&&r.key.rfind("movement::",0)==0&&
        r.key.size()>=6&&r.key.compare(r.key.size()-6,6,".speed")==0;
    return r.component=="DamageInfo"&&((r.offset==4&&(m==Damage||m==Standard))||
                                      (r.offset==8&&(m==Damage||m==Durable)));
}
// Record browser mirrors are not consumers. Unknown and cross-faction users
// exclude a link even when their pages are outside the current search.
inline bool isolated(const catalog::Catalog& cat,const catalog::Row& r,const std::set<std::string>& names){
    auto group=cat.byLink.find(r.link);
    if(group==cat.byLink.end())return false;
    for(auto* alias:group->second){
        if(!alias||!alias->object)return false;
        if(alias->object->category=="damage"&&r.component=="DamageInfo")continue;
        if(alias->object->faction!=r.object->faction)return false;
        for(const auto& user:alias->also)if(!names.count(user))return false;
        for(const auto& user:alias->alsoIf)if(!names.count(user))return false;
    }
    return true;
}
inline bool scale(double base,double tenths,bool integral,double low,double high,double& result){
    if(!std::isfinite(base)||base<0||tenths<0||tenths>100)return false;
    double value=base*tenths/10.;
    if(integral)value=std::round(value);
    if(!std::isfinite(value)||value<low||value>high)return false;
    result=value;return true;
}
}
