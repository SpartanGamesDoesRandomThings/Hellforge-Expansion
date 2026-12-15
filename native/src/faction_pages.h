#pragma once
#include "faction_batch.h"
#include <algorithm>
#include <string_view>
namespace faction_batch {
struct Control { Metric metric; const char* label; const char* section; const char* help; };
inline constexpr Control controls[]={
    {Spawn,"Spawn weights","Spawning","Scales D1–D11 roster weights next mission. Equal changes can leave relative odds unchanged."},
    {Groups,"Group weights","Spawning","Scales group selection weights next mission, not the number of enemies in a group."},
    {Damage,"All attack damage","Attack damage","Scales standard and durable attack damage. Separate settings below take priority."},
    {Standard,"Standard damage","Attack damage","Scales standard damage from mapped attacks. Records shared outside this faction are skipped."},
    {Durable,"Durable damage","Attack damage","Scales damage to durable targets. Records shared outside this faction are skipped."},
    {Health,"Health","Health & movement","Scales main health on new spawns. Armor zones stay separate."},
    {Speed,"Movement speed","Health & movement","Scales movement speeds for mapped AI states. New spawns may be required."}
};
struct Scope { const char* id; const char* label; };
inline constexpr Scope scopes[]={{"terminids","All Terminids"},{"automatons","All Automatons"},{"illuminate","All Illuminate"}};
template<class Field> inline bool isControl(const Field& f){
    return f.component&&std::string_view(f.component)=="FactionBatch";
}
template<class Fields,class Pages,class Categories,class Keep>
void append(Fields& fields,Pages& pages,const Categories& cats,Keep keep,unsigned floatType){
    for(const auto& scope:scopes){
        const auto it=std::find_if(cats.begin(),cats.end(),[&](const char* cat){return std::string_view(cat)==name(scope.id);});
        if(it==cats.end())continue;
        int first=int(fields.size());
        for(const auto& control:controls){
            typename Fields::value_type f{};
            f.label=control.label;f.section=control.section;f.target=scope.label;
            f.component="FactionBatch";f.key=scope.id;f.offset=unsigned(control.metric);
            f.type=floatType;f.low=0;f.high=10;f.base=1;f.timing="now";
            f.help=keep(std::string(control.help)+" 2x doubles stock, 0.5x halves it. Apply saves individual values and returns this tool to 1x. Reset clears this stat across the faction, including individual overrides.");
            fields.push_back(f);
        }
        pages.push_back({scope.label,first,int(fields.size())-first,int(it-cats.begin())});
    }
}
template<class Fields,class Pages,class Iter>
void pinFirst(const Fields& fields,const Pages& pages,Iter begin,Iter end){
    auto hit=std::find_if(begin,end,[&](int index){return isControl(fields[pages[index].first]);});
    if(hit!=end)std::rotate(begin,hit,hit+1);
}
}
