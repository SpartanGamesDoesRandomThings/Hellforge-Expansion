#pragma once
#include <optional>
#include <cstdint>

namespace hfe {
// Game-thread only. Adapter must report the authoritative native Toggle HUD
// state, not key state or individual HUD widget visibility. A session token
// changes when the native master-toggle owner is replaced (not merely on a scene
// transition if the same master state survives).
struct HudBackend {
    void* user=nullptr;
    std::optional<bool> (*read)(void*)=nullptr;
    bool (*set)(void*,bool)=nullptr;
    std::optional<std::uint64_t> (*session)(void*)=nullptr;
};
enum class HudResult { ready, unavailable, pending, stale };
// No input synthesis, config changes, or guessed default. Keep this object
// on the game thread. Never destroy an outstanding scope while restoration
// remains pending; the runtime adapter must own forced-close/unload cleanup.
class HudScope {
    std::optional<bool> previous;
    std::optional<std::uint64_t> owner;
    bool usable(const HudBackend& b) const {return b.read && b.set && b.session;}
    void clear(){previous.reset();owner.reset();}
    HudResult ensure(const HudBackend& b,bool target){
        auto state=b.read(b.user);
        if(!state)return HudResult::pending;
        if(*state==target)return HudResult::ready;
        // Even if set reports failure, read back: a partial write may have landed.
        b.set(b.user,target);
        state=b.read(b.user);
        return state && *state==target?HudResult::ready:HudResult::pending;
    }
public:
    bool active() const {return previous.has_value();}
    HudResult open(const HudBackend& b){
        if(!usable(b))return active()?HudResult::pending:HudResult::unavailable;
        auto token=b.session(b.user);
        if(!token)return active()?HudResult::pending:HudResult::unavailable;
        if(active()){
            if(token!=owner)return HudResult::stale;
        }else{
            auto state=b.read(b.user);
            if(!state)return HudResult::unavailable;
            previous=state;owner=token;
        }
        return ensure(b,false);
    }
    HudResult close(const HudBackend& b){
        if(!active())return HudResult::ready;
        if(!usable(b))return HudResult::pending;
        auto token=b.session(b.user);
        if(!token)return HudResult::pending;
        if(token!=owner){clear();return HudResult::stale;}
        auto result=ensure(b,*previous);
        if(result==HudResult::ready)clear();
        return result;
    }
};
}
