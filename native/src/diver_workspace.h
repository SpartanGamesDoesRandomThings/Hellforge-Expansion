#pragma once
#include <string_view>
#include <cstdlib>

// Presentation only: never change catalog keys, record addresses or saved identities.
namespace diver_workspace {
using View = std::string_view;
inline bool starts(View text, View prefix) { return text.substr(0,prefix.size())==prefix; }
inline bool retiredReaction(View key,View target,View object,View component){
    return (target=="Helldiver" || object=="helldiver/Helldiver") &&
        (component=="HitReactComponentData" || starts(key,"extended.diver.knock_") ||
         starts(key,"extended.diver.massive_") || starts(key,"extended.diver.push_"));
}
inline bool retiredPassive(View key) {
    return key=="passives.armor" || key=="passives.second" || starts(key,"extended.diver.passive_") ||
        key=="extended.armor.stack_count" || starts(key,"extended.armor.slot_");
}
inline bool retiredPassiveSaved(View identity) {
    const auto sep=identity.rfind('|');
    return sep!=View::npos && retiredPassive(identity.substr(sep+1));
}
inline bool isObject(View id) { return id=="helldiver/Helldiver"; }
inline View pageName(View id, View original) { return isObject(id)?View("Helldiver"):original; }
inline const char* section(View key, View object={}) {
    if(starts(key,"extended.diver.")){
        auto k=key.substr(15);
        if(starts(k,"effect_"))return "Passive bonuses";
        if(starts(k,"climb_")||starts(k,"vault_")||starts(k,"step_")||starts(k,"reach_"))return "Climbing & vaulting";
        if(starts(k,"slide_"))return "Movement / Sliding";
        if(starts(k,"slope_")||starts(k,"up_")||starts(k,"down_"))return "Movement / Slopes";
        if(starts(k,"water_")||starts(k,"swim_"))return "Movement / Swimming";
        if(k=="jog_decay")return "Stamina";
        if(starts(k,"knock_")||starts(k,"massive_")||starts(k,"push_"))return "Health / Hit reactions";
        if(starts(k,"sight_")||k=="sprint_noise")return "Detection / Sight & noise";
        if(starts(k,"danger_"))return "Detection / Suppression";
        if(starts(k,"hip_")||k=="short_power"||k=="long_power")return "Movement / Aiming & throwing";
        if(k.find("_turn")!=View::npos)return "Movement / Turning";
        return "Other Helldiver settings";
    }
    if(!isObject(object))return "";
    if(key=="helldiver.stamina.cost_climb")return "Climbing & vaulting";
    if(key=="helldiver.speed.swim")return "Movement / Swimming";
    if(starts(key,"helldiver.speed."))return "Movement / Speed";
    if(starts(key,"helldiver.stamina."))return "Stamina";
    if(starts(key,"helldiver.supply."))return "Supplies";
    if(key.find(":zone.")!=View::npos)return "Health / Armor zones";
    if(starts(key,"entity."))return "Health / General";
    if(starts(key,"unit."))return "Size & geometry";
    return "Other Helldiver settings";
}
inline int sectionRank(View name){
    constexpr View order[]={"Health / General","Health / Armor zones","Health / Hit reactions",
        "Climbing & vaulting","Stamina","Movement / Speed","Movement / Turning",
        "Movement / Sliding","Movement / Slopes","Movement / Swimming","Movement / Aiming & throwing",
        "Supplies","Passive bonuses","Detection / Sight & noise",
        "Detection / Suppression","Size & geometry","Other Helldiver settings"};
    for(int i=0;i<int(sizeof(order)/sizeof(*order));++i)if(name==order[i])return i;
    return 100;
}
inline int fieldRank(View key){
    constexpr View climbing[]={"extended.diver.climb_height","extended.diver.climb_air",
        "extended.diver.reach_ground","extended.diver.reach_air","extended.diver.climb_speed_reach",
        "extended.diver.climb_interp","extended.diver.step_height","extended.diver.step_cooldown",
        "helldiver.stamina.cost_climb","extended.diver.vault_stamina"};
    for(int i=0;i<int(sizeof(climbing)/sizeof(*climbing));++i)if(key==climbing[i])return i;
    return 100;
}
}
