#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>

namespace ammo_wheel {
// Build 25480438. Read-only mission HUD facts documented in RESEARCH-LOG.
// Never infer visibility from an action pulse, a key, or a timer.
enum class HudWheel { unavailable, closed, open };
inline constexpr uintptr_t hudCell=54973752, hudBuilt=2417460, wheelClosed=2505800;
template<class Read>
HudWheel readHudWheel(uintptr_t base,size_t bytes,Read read){
    uintptr_t hud=0;
    uint8_t built=0,closed=0;
    if(!base||bytes<hudCell+sizeof hud||!read(base+hudCell,&hud,sizeof hud)||
       !hud||hud>UINTPTR_MAX-wheelClosed||!read(hud+hudBuilt,&built,1)||built!=1||
       !read(hud+wheelClosed,&closed,1)||closed>1)return HudWheel::unavailable;
    return closed?HudWheel::closed:HudWheel::open;
}
struct WheelStats {
    unsigned opens=0,closed=0,unavailable=0,frames=0,draws=0,actionReads=0,presses=0,queued=0;
    unsigned lastDuration=0;
    const char* lastEnd="none";
    const char* route="unknown";
};
struct DirectionEdge {
    bool armed=false;
    bool update(std::optional<bool> pressed){
        bool fire=armed&&pressed.value_or(false);
        armed=pressed&&!*pressed;
        return fire;
    }
};
}
