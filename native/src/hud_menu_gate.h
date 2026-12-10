#pragma once
#include "hud_scope.h"

namespace hfe {
// The loader must issue this only for a completed presentation and certify
// that native gameplay HUD was absent. A game update is not a presentation.
struct HudFrame {
    std::uint64_t serial;
    std::uint64_t owner;
    bool hudFree;
};
enum class HudMenuResult { wait, capture, fallback };
// Game-thread coordinator. The caller supplies the last presented serial
// before hiding and continues to call prepare until capture/fallback. Closing
// cancels preparation, including when no HFE screen has actually appeared.
class HudMenuGate {
    HudScope scope;
    bool requested=false;
    bool confirmed=false;
    std::uint64_t baseline=0;
    std::optional<std::uint64_t> owner;
public:
    bool restorePending() const {return !requested && scope.active();}
    HudMenuResult prepare(const HudBackend& b,std::uint64_t lastPresented,
                          std::optional<HudFrame> frame={}){
        if(!requested){
            if(scope.active())return HudMenuResult::wait; // finish previous restore first
            requested=true;confirmed=false;owner.reset();
        }
        // If the HUD was shown again, an earlier HUD-free frame is no longer
        // valid for opening. Re-arm after the next confirmed hide.
        if(confirmed){
            auto state=b.read?b.read(b.user):std::optional<bool>{};
            if(!state || *state){confirmed=false;owner.reset();}
        }
        auto result=scope.open(b);
        if(result==HudResult::unavailable){requested=false;return HudMenuResult::fallback;}
        if(result!=HudResult::ready){
            confirmed=false;owner.reset();return HudMenuResult::wait;
        }
        auto token=b.session(b.user);
        if(!token){confirmed=false;owner.reset();return HudMenuResult::wait;}
        if(!confirmed || owner!=token){
            baseline=lastPresented;owner=token;confirmed=true;
            return HudMenuResult::wait;
        }
        if(frame && frame->owner==*owner && frame->hudFree && frame->serial>baseline)
            return HudMenuResult::capture;
        return HudMenuResult::wait;
    }
    HudResult close(const HudBackend& b){
        requested=false;confirmed=false;owner.reset();
        return scope.close(b);
    }
};
}
