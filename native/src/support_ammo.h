#pragma once
#include "support_equipment.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace support_ammo {
inline constexpr int maxExtras=3;
inline constexpr uint32_t cycleRequest=UINT32_MAX;
inline constexpr const char* slotKeys[]={"extended.ammo.firstExtra","extended.ammo.third","extended.ammo.fourth"};
inline bool indexedSupport(const std::string& name){
    const auto* p=support_equipment::profile(name);
    return p && support_equipment::groupRank(p->group)<7;
}
inline int count(double value){
    return std::isfinite(value)&&value==std::floor(value)&&value>=0&&value<=maxExtras?(int)value:maxExtras;
}
template<class Known> inline void append(std::vector<uint32_t>& rounds,double value,Known known){
    if(!std::isfinite(value)||value<=0||value>=cycleRequest||value!=std::floor(value))return;
    auto id=(uint32_t)value;
    if(known(id)&&std::find(rounds.begin(),rounds.end(),id)==rounds.end()&&rounds.size()<maxExtras)rounds.push_back(id);
}
inline uint32_t next(const std::vector<uint32_t>& rounds,uint32_t current){
    if(rounds.empty())return 0;
    if(!current)return rounds.front();
    auto i=std::find(rounds.begin(),rounds.end(),current);
    return i==rounds.end()||++i==rounds.end()?0:*i;
}
inline bool nativeAlternate(const catalog::Object& o){
    for(const auto* r:o.rows)if(r->key.rfind("projectile.programmable.",0)==0||
       r->key.rfind("damage.programmable.",0)==0||r->key.rfind("function_missile.",0)==0)return true;
    return false;
}
} // namespace support_ammo
