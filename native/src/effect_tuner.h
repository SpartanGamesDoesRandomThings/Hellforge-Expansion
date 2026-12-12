#pragma once
#include "armor_effect_menu.h"
#include "original_value.h"
#include <algorithm>
#include <cmath>

namespace effect_tuner {
using armor_menu::Spec;
// Stored zero means inherit. Even a numeric zero can be an explicit choice.
inline const Spec* find(std::string_view key,int count){
    if(count<2||key.size()<22)return nullptr;
    auto prefix=key.substr(0,22);
    if(prefix!="extended.armor.effect_"&&prefix!="extended.diver.effect_")return nullptr;
    for(auto& spec:armor_menu::specs)
        if(spec.op&&int(spec.count)+1==count&&std::string_view(spec.name).substr(22)==key.substr(22))return &spec;
    return nullptr;
}
inline double baseline(const Spec& s){
    if(s.key==0x54A69284u)return 1.5;
    return s.op==2?1.:0.;
}
inline double amount(const Spec& s,double index){
    return index>=1&&index<=s.count&&index==std::floor(index)?s.values[int(index)-1]:baseline(s);
}
inline int closest(const Spec& s,double value){
    int best=0;
    for(unsigned i=1;i<s.count;++i)
        if(std::abs(value-s.values[i])<std::abs(value-s.values[best]))best=int(i);
    return best+1;
}
inline int step(const Spec& s,int index,int delta){
    if(!index){
        const double stock=baseline(s);
        index=closest(s,stock);
        if(amount(s,index)>stock&&delta>0)--index;
    }
    return std::clamp(index+delta,1,int(s.count));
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
