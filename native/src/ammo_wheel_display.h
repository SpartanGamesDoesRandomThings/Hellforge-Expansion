#pragma once
#include "ammo_wheel_snapshot.h"

namespace ammo_wheel {
// Presentation alone. Never returns a Request or accepts navigation input.
struct DisplayChoices {
    std::vector<Entry> entries;
    std::optional<size_t> highlighted;
    std::optional<size_t> loading;
};
// Actual factory feeds are shown only for an observed bound ammo selector.
// The underlying records may exist without a selectable alternate.
inline std::vector<Entry> factoryDisplay(const EquippedPreview& v){
    if(v.nativeFunctionType!=4&&v.nativeFunctionType!=8)
        return {{{Origin::factory,0},0,"Factory ammunition",v.weapon}};
    std::string primary="Factory primary",alternate="Factory alternate";
    if(v.weapon=="SG-20 Halt"&&v.nativeFunctionType==4){primary="Flechette";alternate="Stun";}
    if(v.nativeFunctionType==8){
        if(v.weapon=="AC-8 Autocannon"){primary="APHET";alternate="Flak";}
        if(v.weapon=="GR-8 Recoilless Rifle"){primary="HEAT";alternate="High explosive";}
        if(v.weapon=="RL-77 Airburst Rocket Launcher"){primary="Flak";alternate="Cluster bomb";}
        // HD2Runtime WeaponFeedCapabilities 0.50.1: the additional native
        // programmable rows are guidance-off and artillery. Retain generic
        // primary where upstream has no explicit presentation metadata.
        if(v.weapon=="P-33 Missile Pistol"||v.weapon=="P-92 Warrant"){alternate="Non-Guided";}
        if(v.weapon=="StA-X3 W.A.S.P. Launcher"){alternate="Artillery";}
    }
    return {{{Origin::factory,0},0,primary,v.weapon},{{Origin::factory,1},0,alternate,v.weapon}};
}
inline DisplayChoices displayChoices(const EquippedPreview& v){
    DisplayChoices out;
    if(!v.available()||!v.session)return out;
    auto choices=v.choices();
    if(choices.size()<2)return out; // no configured HFE ammo, no column
    out.entries=factoryDisplay(v);
    if(v.factoryEffective()){
        if(out.entries.size()==1)out.highlighted=0;
        else if(v.nativeFunctionValue&&*v.nativeFunctionValue<out.entries.size())
            out.highlighted=*v.nativeFunctionValue;
    }
    for(const auto& e:choices)if(e.key.origin==Origin::extra){
        const size_t i=out.entries.size();
        if(e.projectile==v.activeExtra)out.highlighted=i;
        if(e.projectile==v.pendingExtra)out.loading=i;
        out.entries.push_back(e);
    }
    return out;
}
// Fallback when the loader cannot report actual native menu visibility.
// The user assigns their existing menu hold binding; a tap does not show
// wedges. A lost focus/owner/weapon requires release before reopening.
class DisplayHold {
    bool armed_=false, timing_=false;
    uint64_t started_=0;
    Context owner_{};
public:
    bool update(bool down,bool eligible,uint64_t now,Context c,uint64_t delay){
        if(!eligible){armed_=false;timing_=false;return false;}
        if(!down){armed_=true;timing_=false;return false;}
        if(!armed_)return false;
        if(!timing_){owner_=c;started_=now;timing_=true;}
        if(owner_.session!=c.session||owner_.resource!=c.resource||owner_.entity!=c.entity||now<started_){
            armed_=false;timing_=false;return false;
        }
        return now-started_>=delay;
    }
};
}
