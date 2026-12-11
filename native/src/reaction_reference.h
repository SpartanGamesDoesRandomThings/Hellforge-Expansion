#pragma once
#include <cstring>
// Community reference: Darctor/Helldivers2_RawData, 2026-09-22 v1.007.100,
// Player Clone (Avatar) 0x4D1C334D294DFA97, corroborated by shalzuth/HelldiversData.
// Not an executable-fingerprint-confirmed factory read; never a write destination.
namespace hfe {
inline bool hitReactionReference(const char* key,double& value){
    if(!key)return false;
    struct Entry {const char* key;double value;};
    static constexpr Entry entries[]={
        {"extended.diver.push_scale",1},
        {"extended.diver.push_cap",10000},
        {"extended.diver.push_gate",25},
        {"extended.diver.massive_gate",10},
        {"extended.diver.massive_cooldown",0.5},
        {"extended.diver.massive_duration",0.5},
        {"extended.diver.knock_ragdoll",1},
        {"extended.diver.push_min_time",1},
        {"extended.diver.push_max_time",5},
        {"extended.diver.massive_enabled",1},
        {"extended.diver.knock_enabled",1},
    };
    for(const auto& e:entries)if(!std::strcmp(e.key,key)){value=e.value;return true;}
    return false;
}
}
