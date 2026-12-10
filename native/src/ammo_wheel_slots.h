#pragma once
#include "ammo_wheel.h"
#include <array>
#include <functional>
namespace ammo_wheel {
inline constexpr const char* slotKeys[]={"extended.ammo.firstExtra","extended.ammo.third","extended.ammo.fourth"};
struct Slots {
    unsigned enabled=0;
    std::array<uint32_t,maxExtras> configured{};
    // Physical slot identity is retained across empty and duplicate positions.
    bool operator==(const Slots& o)const{return enabled==o.enabled && configured==o.configured;}
    bool operator!=(const Slots& o)const{return !(*this==o);}
    std::vector<uint32_t> cycle()const{
        std::vector<uint32_t> out;
        for(unsigned i=0;i<enabled && i<configured.size();++i){
            auto id=configured[i];
            if(id && std::find(out.begin(),out.end(),id)==out.end())out.push_back(id);
        }
        return out;
    }
    std::vector<Entry> extras(const std::function<std::string(uint32_t)>& label)const{
        std::vector<Entry> out;
        for(unsigned i=0;i<enabled && i<configured.size();++i){
            const auto id=configured[i];if(!id)continue;
            auto name=label(id);if(name.empty())continue;
            out.push_back({{Origin::extra,i},id,name,name});
        }
        return out;
    }
};
template<class Known>
Slots decodeSlots(unsigned count,const std::array<double,maxExtras>& values,Known known){
    Slots s;s.enabled=std::min(count,maxExtras);
    for(unsigned i=0;i<maxExtras;++i){
        const auto v=values[i];
        if(std::isfinite(v)&&v>0&&v<invalidProjectile&&v==std::floor(v)&&known(static_cast<uint32_t>(v)))
            s.configured[i]=static_cast<uint32_t>(v);
    }
    return s;
}
} // namespace ammo_wheel
