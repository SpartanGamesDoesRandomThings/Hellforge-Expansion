#pragma once
#include "json.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>
#include <deque>
#include <string>
#include <string_view>

// Per-kit requests only. A selected choice is not proof of gameplay activation.
namespace armor_effect_profiles {
inline std::string key(std::string_view global){
    constexpr std::string_view prefix="extended.diver.effect_";
    if(global.substr(0,prefix.size())!=prefix)return {};
    return "extended.armor.effect_"+std::string(global.substr(prefix.size()));
}
inline bool isKey(std::string_view k){
    return k.substr(0,22)=="extended.armor.effect_";
}
inline unsigned choice(double n,unsigned count){
    return std::isfinite(n)&&n>=1&&n<=count&&n==std::floor(n)?unsigned(n):0;
}
template<size_t N> using Profile=std::array<unsigned,N>;
template<size_t N,typename Effect>
Profile<N> read(const hfjson::Value* group,const Effect (&effects)[N]){
    Profile<N> result{};
    if(group)for(size_t i=0;i<N;++i)result[i]=choice(group->GetNumber(key(effects[i].name),0),effects[i].count);
    return result;
}
template<size_t N>
Profile<N> select(const std::map<uint32_t,Profile<N>>& profiles,uint32_t kit,bool solo){
    if(solo&&kit){auto i=profiles.find(kit);if(i!=profiles.end())return i->second;}
    return {};
}
template<size_t N> bool any(const Profile<N>& profile){
    for(auto v:profile)if(v)return true;
    return false;
}
// Session-bounded archive; caller serializes access.
struct Evidence { uint32_t supplied=0,native=0,global=0,composed=0,composeUnavailable=0; };
inline void count(uint32_t& n){if(n!=UINT32_MAX)++n;}
// Read-only scalar composition. No writes to shared native passive definitions.
// Match both the key and operation; unknown/mismatched operations stay native.
struct Modifier { uint32_t key,op; float value; uint32_t text; };
static_assert(sizeof(Modifier)==16);
inline bool compose(const Modifier& native,const Modifier& extra,Modifier& result){
    if(native.key!=extra.key||native.op!=extra.op||(native.op!=1&&native.op!=2)||
       !std::isfinite(native.value)||!std::isfinite(extra.value)||native.value<0||extra.value<0)return false;
    const double combined=native.op==1?double(native.value)+extra.value:double(native.value)*extra.value;
    if(!std::isfinite(combined)||combined>std::numeric_limits<float>::max())return false;
    result=native;result.value=static_cast<float>(combined);return true;
}
// Addresses of immutable returned rows remain stable throughout the session.
// Bounded: exhaustion declines composition instead of evicting a live pointer.
template<size_t Limit=4096> struct CompositionCache {
    std::map<std::array<uint32_t,4>,Modifier> rows;
    Modifier* resolve(const Modifier& native,const Modifier& extra){
        Modifier result{};if(!compose(native,extra,result))return nullptr;
        uint32_t bits=0;std::memcpy(&bits,&result.value,sizeof bits);
        const std::array<uint32_t,4> id{result.key,result.op,bits,result.text};
        auto it=rows.find(id);if(it!=rows.end())return &it->second;
        if(rows.size()>=Limit)return nullptr;
        return &rows.emplace(id,result).first->second;
    }
};
template<size_t N> struct Observation {
    uint32_t kit=0,kitPassive=UINT32_MAX,appliedPassive=UINT32_MAX;
    Profile<N> profile{};
    std::array<Evidence,N> counts{};
};
template<size_t N,size_t Limit=128> struct History {
    static_assert(Limit>0);
    std::deque<Observation<N>> records;
    uint32_t dropped=0;
    void preserve(const Observation<N>& old){
        if(!old.kit||!any(old.profile))return;
        if(records.size()==Limit){records.pop_front();if(dropped!=UINT32_MAX)++dropped;}
        records.push_back(old);
    }
};
}
