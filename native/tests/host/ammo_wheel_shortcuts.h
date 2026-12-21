#pragma once
#include "../../src/ammo_wheel_snapshot.h"
#include <array>
namespace ammo_wheel {
// Stable physical slots, independent of the compact wheel's wedge order.
// Index 0 returns to native; 1-3 address actual configured slots; 4 cycles.
inline constexpr unsigned shortcutCount=5,cycleShortcut=4;
using ShortcutKeys=std::array<unsigned,shortcutCount>;
inline bool validShortcut(unsigned key){return (key>0&&key<255&&key!=27&&key!=119&&key!=120)||(key>=256&&key<272);}
inline std::optional<Request> shortcutRequest(const EquippedPreview& view,unsigned action){
    const auto choices=view.choices();
    if(!view.session||choices.size()<2||action>=shortcutCount)return {};
    if(action==cycleShortcut){
        auto it=std::find_if(choices.begin(),choices.end(),[&](const Entry& e){return e.key==view.current();});
        if(it!=choices.end())return Request{view.context(),choices[(size_t(it-choices.begin())+1)%choices.size()]};
        return {};
    }
    const Key wanted=action?Key{Origin::extra,action-1}:Key{Origin::factory,0};
    for(const auto& e:choices)if(e.key==wanted)return Request{view.context(),e};
    return {}; // no remapping when a physical slot is absent or deduplicated
}
class ShortcutEdges {
    ShortcutKeys last_{};
    std::array<bool,shortcutCount> down_{};
    bool enabled_=false;
public:
    // Observe continuously while blocked. Rebinding, focus regain, and closing
    // the editor require a fresh press rather than firing an already-held key.
    std::optional<unsigned> update(const ShortcutKeys& keys,const std::array<bool,shortcutCount>& down,bool enabled){
        std::optional<unsigned> action;
        bool ambiguous=false;
        for(unsigned i=0;i<shortcutCount;++i){
            if(enabled&&enabled_&&validShortcut(keys[i])&&keys[i]==last_[i]&&down[i]&&!down_[i]){
                if(action)ambiguous=true;else action=i;
            }
        }
        last_=keys;down_=down;enabled_=enabled;
        return ambiguous?std::nullopt:action;
    }
};
}
