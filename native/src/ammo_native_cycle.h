#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

namespace ammo_wheel {
// HD2Runtime weapon-feeds: Magazine (4) and ProgrammableAmmo (8) are
// actual native ammo selectors. Handling functions are never ammo input.
struct NativeCycleBinding {
    unsigned side=2, function=0;
    bool operator==(const NativeCycleBinding& o)const{return side==o.side&&function==o.function;}
    bool operator!=(const NativeCycleBinding& o)const{return !(*this==o);}
};
inline NativeCycleBinding cycleBinding(std::array<uint32_t,2> binding,bool =false){
    NativeCycleBinding result;
    for(unsigned i=0;i<2;++i)if(binding[i]==4||binding[i]==8){
        if(result.side<2)return {}; // ambiguous dual selector
        result={i,binding[i]};
    }
    return result;
}
inline unsigned freeAmmoSide(bool known,std::array<uint32_t,2> binding){
    if(!known||binding[0]==4||binding[0]==8||binding[1]==4||binding[1]==8)return 2;
    return binding[0]==0?0:binding[1]==0?1:2;
}
// The HFE output uses the recipient's primary feed. The native alternate
// remains untouched when no HFE donor is effective. Only verified binary
// ammunition selectors may be normalized, with a single readback-checked press.
template<class Press,class Read>
bool ensurePrimaryFeed(NativeCycleBinding binding,std::optional<uint32_t>& value,Press press,Read read){
    if(binding.side>=2)return true; // no native ammo selector on this weapon
    if((binding.function!=4&&binding.function!=8)||!value||*value>1)return false;
    if(*value==0)return true;
    if(!press(binding.function))return false;
    value=read(binding.side);
    return value&&*value==0;
}
class NativeCycle {
    NativeCycleBinding binding_{};
    std::optional<uint32_t> previous_;
public:
    void reset(){binding_={};previous_.reset();}
    void baseline(NativeCycleBinding b,std::optional<uint32_t> value){
        binding_=b;previous_=value&&*value<=1?value:std::nullopt;
    }
    // Native binary ammo order is primary (0), alternate (1), then HFE
    // extras. The transition from 1 to 0 enters extras even when the
    // weapon was equipped on its alternate feed. Runtime normalization
    // rebaselines readback after a synthetic primary-only feed press.
    std::optional<uint32_t> update(NativeCycleBinding b,std::optional<uint32_t> value,
        const std::vector<uint32_t>& rounds,uint32_t current){
        if(b!=binding_||!value||*value>1||!previous_||b.side>=2){
            baseline(b,value);return {};
        }
        const auto prior=*previous_;
        if(*value==prior)return {};
        previous_=value;
        if(rounds.empty())return {};
        if(!current){
            if(prior!=1||*value!=0)return {};
            return rounds.front();
        }
        auto it=std::find(rounds.begin(),rounds.end(),current);
        if(it==rounds.end()||++it==rounds.end())return 0u;
        return *it;
    }
};
}
