#pragma once
#include <cstdint>
namespace ammo_wheel {
// The action is the only opener. A button already down on that edge can
// supply the missing release when the game emits a short action pulse.
struct WheelLifetime {
    enum class End { none, released, lost, timeout };
    uint64_t started=0;
    uint32_t initial=0;
    bool extended=false;
    unsigned nativeFrames=0;
    void begin(uint64_t now,uint32_t buttons){
        started=now;initial=buttons;extended=false;nativeFrames=1;
    }
    End tick(uint64_t now,bool native,bool readable,uint32_t buttons){
        if(now<started)return End::lost;
        if(initial&&!readable)return End::lost;
        const bool held=initial&&(buttons&initial)==initial;
        if(native){
            ++nativeFrames;
            if(!held)initial=0;
            return End::none;
        }
        if(held){
            if(now-started>=30000)return End::timeout;
            extended=true;
            return End::none;
        }
        return End::released;
    }
};
struct WheelStats {
    unsigned opens=0,padOpens=0,tracked=0,extended=0,release=0,cancel=0,queued=0;
    unsigned lastNativeFrames=0,lastDuration=0;
    const char* lastEnd="none";
};
}
