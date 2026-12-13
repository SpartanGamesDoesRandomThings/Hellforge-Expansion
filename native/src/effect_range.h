#pragma once
#include <algorithm>
#include <cmath>

namespace effect_range {
inline constexpr unsigned slideMax=20;
inline constexpr double fullProtection=8.5;
// Preserve the shipped 1-based indices. Additional slots represent a linear
// grid starting at the first supported value. Slot zero always means inherit.
template<class S> constexpr unsigned units(const S& s){
    if(s.op==2)return 100;
    if(s.op==3)return 20;
    return s.key==0xAFAE3B47u?10:1;
}
template<class S> constexpr unsigned maximum(const S& s){
    if(s.op==2)return 20;
    if(s.op==3)return 120;
    return s.key==0xAFAE3B47u?1000:100;
}
template<class S> constexpr unsigned limit(const S& s){
    return s.op?s.count+unsigned((maximum(s)-s.values[0])*units(s))+1:s.count;
}
template<class S> constexpr double decode(const S& s,unsigned slot){
    return slot<=s.count?s.values[slot-1]:s.values[0]+double(slot-s.count-1)/units(s);
}
template<class S> int encode(const S& s,double value){
    const double bounded=std::clamp(value,s.values[0],double(maximum(s)));
    const unsigned tick=unsigned(std::round((bounded-s.values[0])*units(s)));
    const double rounded=s.values[0]+double(tick)/units(s);
    for(unsigned i=0;i<s.count;++i)if(std::abs(s.values[i]-rounded)<1e-9)return int(i+1);
    return int(s.count+1+tick);
}
}
