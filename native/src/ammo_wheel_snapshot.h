#pragma once
#include "ammo_wheel_slots.h"
namespace ammo_wheel {
// Game-thread observation, copied for presentation. Factory key zero means
// release the HFE override; it never identifies or changes a native mode.
struct EquippedPreview {
    uint64_t resource=0,revision=0,session=0;
    uint32_t entity=0,activeExtra=0,pendingExtra=0;
    std::string weapon;
    Slots slots;
    std::vector<Entry> extras;
    // Informational only. A live function value is not menu visibility or a
    // proof of how many factory modes exist.
    std::optional<uint32_t> nativeFunctionValue;
    unsigned nativeFunctionType=0;
    std::array<uint32_t,2> functions{}; // live left/right controls for HUD clearance
    unsigned extraSide=2; // unused native wheel direction, 2 if none
    Context context()const{return {session,resource,revision,entity};}
    bool available() const{return resource && entity && !weapon.empty();}
    bool hasExtras()const{
        for(const auto& e:extras)
            if(e.key.origin==Origin::extra&&e.key.value<slots.enabled&&e.projectile&&
               e.projectile!=invalidProjectile&&!e.name.empty())return true;
        return false;
    }
    std::vector<Entry> choices() const{
        if(!available())return {};
        return entries({{{Origin::factory,0},0,"Native ammunition",weapon}},extras,slots.enabled);
    }
    std::optional<uint32_t> resolve(const Request& r)const{
        if(!available() || !session || !(r.context==context()))return {};
        for(const auto& e:choices())if(e.key==r.entry.key && e.projectile==r.entry.projectile)return e.projectile;
        return {};
    }
    // Actual firing authority is distinct from a pending selection. A donor
    // that is still loading does not deselect the currently effective source.
    bool factoryEffective()const{return activeExtra==0;}
    Key effective()const{
        for(const auto& e:choices())if(e.key.origin==Origin::extra && e.projectile==activeExtra)return e.key;
        return {Origin::factory,0};
    }
    Key current()const{
        auto list=choices();
        for(const auto& e:list)if(e.key.origin==Origin::extra && e.projectile==(pendingExtra?pendingExtra:activeExtra))return e.key;
        return {Origin::factory,0};
    }
};
}
// Copy under a short lock; renderer never accesses game pointers.
ammo_wheel::EquippedPreview ammo_equipped_preview();

// Explicit, context-bound HFE selection, queued for the game thread. Does not change factory mode.
bool ammo_request_extra(const ammo_wheel::Request& request);
