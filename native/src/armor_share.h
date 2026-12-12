#pragma once
#include "armor_effect_profiles.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace armor_share {
enum Weight {Light,Medium,Heavy,Unknown};
struct Kit {const char* name;Weight weight;};
inline constexpr Kit kits[]={
#include "armor_weights.inc"
};
inline const char* label(Weight weight){
    constexpr const char* names[]={"Light","Medium","Heavy","Other armor"};
    return names[weight];
}
inline Weight weightOf(std::string_view name){
    for(const auto& kit:kits)if(name==kit.name)return kit.weight;
    return Unknown;
}
inline int rank(std::string_view group){
    for(auto weight:{Light,Medium,Heavy})if(group==label(weight))return weight;
    return Unknown;
}
inline std::string destination(std::string_view key){
    if(key=="extended.armor.passive"||armor_effect_profiles::isKey(key))return std::string(key);
    return armor_effect_profiles::key(key);
}
// Decide before substituting the displayed native passive for Original.
inline bool restoreDefault(double value,bool stagedReset){
    return stagedReset || value==0;
}
inline bool transferable(std::string_view key,double value,bool reset){
    if(reset)return true;
    if(!std::isfinite(value)||value<=0)return false;
    // These two base passives require packages supplied by the original kit.
    return key!="extended.armor.passive"||(value!=17&&value!=19);
}
struct Target {std::string name;Weight weight;int index;bool added=false,staged=false,clearing=false,automatic=false;};
struct Dialog {
    std::string key,title,query;
    double value=0;
    std::vector<Target> targets;
    std::set<int> chosen,reverts;
    bool addedOnly=false;
    int first=0;
    bool typing=false,reset=false;
    bool open()const{return !key.empty();}
    void toggle(int index){
        reverts.erase(index);
        if(!chosen.erase(index))chosen.insert(index);
    }
    void close(){*this=Dialog{};}
    template<class Stage> int stage(Stage write){
        int count=0;
        for(const auto& target:targets)if(chosen.count(target.index)){
            const bool clear=reset||reverts.count(target.index);
            if(write(target,clear?0:value,clear))++count;
        }
        close();
        return count;
    }
};
}
