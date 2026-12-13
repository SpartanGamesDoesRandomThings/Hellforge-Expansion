#pragma once
#include "armor_effect_menu.h"
#include "original_value.h"
#include "effect_range.h"
#include <algorithm>
#include <cmath>

namespace effect_tuner {
using armor_menu::Spec;
// Stored zero means inherit. Even a numeric zero can be an explicit choice.
inline const Spec* find(std::string_view key,int count){
    if(key.size()<22)return nullptr;
    auto prefix=key.substr(0,22);
    if(prefix!="extended.armor.effect_"&&prefix!="extended.diver.effect_")return nullptr;
    for(auto& spec:armor_menu::specs)
        if(spec.op&&(!count||int(spec.count)+1==count)&&std::string_view(spec.name).substr(22)==key.substr(22))return &spec;
    return nullptr;
}
// The editor limits slider span in displayed units, never in saved slot IDs.
struct SliderRange {
    double low,high;
    bool visible()const{return high>low&&high-low<=10000;}
};
inline SliderRange sliderRange(const Spec* spec,double low,double high){
    // Keep the full saved/typed range, but make the useful tenths draggable.
    if(spec&&spec->key==0xAFAE3B47u)return {0,effect_range::fullProtection};
    if(spec)return {spec->values[0],double(effect_range::maximum(*spec))};
    return {low,high};
}
inline double baseline(const Spec& s){
    if(s.key==0x54A69284u)return 1.5;
    return s.op==2?1.:0.;
}
inline double amount(const Spec& s,double index){
    return index>=1&&index<=effect_range::limit(s)&&index==std::floor(index)
        ?effect_range::decode(s,unsigned(index)):baseline(s);
}
inline int closest(const Spec& s,double value){
    return effect_range::encode(s,value);
}
inline int step(const Spec& s,int index,int delta){
    return closest(s,amount(s,index)+double(delta)/effect_range::units(s));
}
inline bool binary(std::string_view key){
    return (key.substr(0,22)=="extended.armor.effect_"||key.substr(0,22)=="extended.diver.effect_")&&
           (key.substr(22)=="flinch"||key.substr(22)=="leg_immunity");
}
inline std::string format(const Spec& s,double value){
    return hfe::tunerNumber(value)+(s.op==2?"x":s.op==3?" s":"");
}
inline std::string display(const Spec& s,double index){
    const auto stock=baseline(s),value=amount(s,index);
    auto text=format(s,value);
    if(index==0)return text;
    if(stock==value)return text+" (set)";
    return "Stock: "+format(s,stock)+"  |  "+text;
}
}
