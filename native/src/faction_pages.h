#pragma once
#include "faction_batch.h"
#include "spawn_pages.h"
#include <algorithm>
#include <string_view>
namespace faction_batch {
struct Control { Metric metric; const char* label; const char* section; const char* help; };
inline constexpr Control controls[]={
    {Spawn,"Spawn weights","Unit rosters","Scales D1–D11 roster weights next mission. Equal changes can leave relative odds unchanged."},
    {Groups,"Group weights","Group compositions","Scales group selection weights next mission, not the number of enemies in a group."},
    {Damage,"All attack damage","Attack damage","Scales standard and durable attack damage. Separate settings below take priority."},
    {Standard,"Standard damage","Attack damage","Scales standard damage from mapped attacks. Records shared outside this faction are skipped."},
    {Durable,"Durable damage","Attack damage","Scales damage to durable targets. Records shared outside this faction are skipped."},
    {Health,"Health","Health & movement","Scales main health on new spawns. Armor zones stay separate."},
    {Speed,"Movement speed","Health & movement","Scales movement speeds for mapped AI states. New spawns may be required."}
};
struct Scope { const char* id; const char* label; bool spawn; };
inline constexpr Scope scopes[]={
    {"terminids","All Terminids",false},{"automatons","All Automatons",false},{"illuminate","All Illuminate",false},
    {"terminids","All Terminid Spawns",true},{"automatons","All Automaton Spawns",true},
    {"illuminate","All Illuminate Spawns",true},{"super_earth","All SEAF Spawns",true},
    {"unassigned","All Unassigned Spawns",true}
};
template<class Field> inline bool isControl(const Field& f){
    return f.component&&std::string_view(f.component)=="FactionBatch";
}
template<class Fields,class Pages,class Categories,class Keep>
void append(Fields& fields,Pages& pages,Categories& cats,Keep keep,unsigned floatType,const catalog::Catalog& data){
    std::map<std::string,std::set<Metric>> available;
    for(const auto& r:data.rows){
        if(!r.object||!spawn_pages::record(*r.object))continue;
        auto id=r.object->faction.empty()?std::string("unassigned"):r.object->faction;
        for(auto metric:{Spawn,Groups})if(matches(r,id,metric))available[id].insert(metric);
    }
    for(const auto& scope:scopes){
        if(scope.spawn&&!available.count(scope.id))continue;
        const char* tab=scope.spawn?spawn_pages::tab(scope.id):name(scope.id);
        auto it=std::find_if(cats.begin(),cats.end(),[&](const char* cat){return std::string_view(cat)==tab;});
        int category=int(it-cats.begin());
        if(it==cats.end()){
            if(!scope.spawn)continue;
            cats.push_back(tab);
        }
        int first=int(fields.size());
        for(const auto& control:controls){
            bool weight=control.metric==Spawn||control.metric==Groups;
            if(weight!=scope.spawn)continue;
            if(weight&&!available.at(scope.id).count(control.metric))continue;
            typename Fields::value_type f{};
            f.label=control.label;f.section=control.section;f.target=scope.label;
            f.component="FactionBatch";f.key=scope.id;f.offset=unsigned(control.metric);
            f.type=floatType;f.low=0;f.high=10;f.base=1;f.timing="now";
            f.help=keep(std::string(control.help)+" 2x doubles stock, 0.5x halves it. Apply saves individual values and returns this tool to 1x. Reset clears this stat across the faction, including individual overrides.");
            fields.push_back(f);
        }
        pages.push_back({scope.label,first,int(fields.size())-first,category});
    }
}
template<class Fields,class Pages,class Iter>
void pinFirst(const Fields& fields,const Pages& pages,Iter begin,Iter end){
    auto hit=std::find_if(begin,end,[&](int index){return isControl(fields[pages[index].first]);});
    if(hit!=end)std::rotate(begin,hit,hit+1);
}
}
