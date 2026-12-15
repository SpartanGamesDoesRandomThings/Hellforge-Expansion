#pragma once
#include "catalog.h"
#include <map>
#include <string_view>

namespace spawn_pages {
inline bool record(const catalog::Object& o){
    return o.category=="rosters"||o.category=="compositions";
}
inline const char* tab(std::string_view faction){
    if(faction=="terminids")return "Terminid Spawns";
    if(faction=="automatons")return "Automaton Spawns";
    if(faction=="illuminate")return "Illuminate Spawns";
    if(faction=="super_earth")return "SEAF Spawns";
    return "Other Spawns";
}
inline std::string group(const catalog::Object& o){
    if(o.category=="rosters")return "Unit rosters";
    auto split=o.name.find(':');
    return split==std::string::npos?"Group compositions":o.name.substr(0,split)+" groups";
}
inline std::string bucket(const catalog::Object& o){
    return "@spawn|"+o.category+"|"+o.faction+"|"+o.name;
}
inline std::string variant(const catalog::Object& o){
    for(std::string prefix:{"Terminids · ","Automatons · ","Illuminate · "})
        if(o.subtitle.rfind(prefix,0)==0)return o.subtitle.substr(prefix.size());
    return o.subtitle.empty()?o.id:o.subtitle;
}
// A generated legacy page can join a catalog bucket only if every typed
// address has one owner, and that owner is the same throughout the page.
struct Owners {
    std::map<std::string,const catalog::Object*> byAddress;
    void add(const std::string& address,const catalog::Object& obj){
        auto entry=byAddress.emplace(address,&obj);
        if(!entry.second)entry.first->second=nullptr;
    }
    template<class Page,class Fields,class Address>
    const catalog::Object* resolve(const Page& page,const Fields& fields,Address address)const{
        const catalog::Object* owner=nullptr;
        for(int i=0;i<page.count;++i){
            const auto found=byAddress.find(address(fields[page.first+i]));
            if(found==byAddress.end()||!found->second||(owner&&found->second!=owner))return nullptr;
            owner=found->second;
        }
        return owner;
    }
};
}
