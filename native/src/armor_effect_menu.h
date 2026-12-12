#pragma once
#include <cstdint>
#include <string_view>
#include <string>
#include "perk_data.h"

namespace armor_menu {
struct Spec {const char* name;uint32_t key,op,count;double values[20];};
inline constexpr Spec specs[]={
#include "effects.inc"
};
// Count distinct passive definitions, not kits, display names or stat rows.
template<class Visit> inline unsigned visitSources(std::string_view name,Visit visit){
    unsigned result=0;
    for(const auto& spec:specs)if(name==spec.name){
        for(const auto& entry:kPerkEntries){
            for(unsigned j=0;j<entry.modifiers;++j){
                const auto& modifier=kPerkItems[entry.first+j];
                if(modifier[0]==spec.key&&modifier[1]==spec.op){
                    visit(entry.id);
                    ++result;
                    break;
                }
            }
        }
        break;
    }
    return result;
}
inline unsigned sources(std::string_view name){
    return visitSources(name,[](uint32_t){});
}
inline std::string group(std::string_view name){
    const auto users=sources(name);
    if(!users)return {};
    return std::string("Additional armor effects / ")+
        (users==1?"1 passive":"Shared by "+std::to_string(users)+" passives");
}
// Resolve through the same passive picker that names this kit's base choices.
template<class Choice>
inline std::string heading(std::string_view name,const Choice* choices,int count){
    std::string names;
    const auto users=visitSources(name,[&](uint32_t id){
        for(int i=0;i<count;++i)if(choices[i].value==id){
            if(!names.empty())names+=" + ";
            names+=choices[i].label;
            break;
        }
    });
    if(names.empty())return {};
    return users>1?"Shared by "+names:names;
}
inline constexpr std::string_view rating="extended.diver.effect_armor_rating";
inline constexpr std::string_view slide="extended.diver.effect_slide_boost";
}
