#include "../../src/hud_scope.h"
#include <cassert>
#include <iostream>
using namespace hfe;
struct Fake {
    bool visible=true,readable=true,writable=true,available=true;
    int writes=0;
    std::uint64_t generation=1;
    HudBackend backend(){
        return {this,[](void* p)->std::optional<bool>{auto& f=*static_cast<Fake*>(p);if(!f.readable)return {};return f.visible;},
        [](void* p,bool v){auto& f=*static_cast<Fake*>(p);++f.writes;if(!f.writable)return false;f.visible=v;return true;},
        [](void* p)->std::optional<std::uint64_t>{auto& f=*static_cast<Fake*>(p);if(!f.available)return {};return f.generation;}};
    }
};
int main(){
    Fake f;auto b=f.backend();HudScope s;
    assert(s.open(b)==HudResult::ready && !f.visible && f.writes==1);
    assert(s.open(b)==HudResult::ready && f.writes==1);
    assert(s.close(b)==HudResult::ready && f.visible && f.writes==2 && !s.active());
    assert(s.close(b)==HudResult::ready && f.writes==2);
    f.visible=false;assert(s.open(b)==HudResult::ready && f.writes==2);
    assert(s.close(b)==HudResult::ready && !f.visible && f.writes==2);
    f.readable=false;assert(s.open(b)==HudResult::unavailable && !s.active() && f.writes==2);
    f.readable=true;f.visible=true;f.writable=false;
    assert(s.open(b)==HudResult::pending && s.active() && f.visible);
    f.writable=true;assert(s.open(b)==HudResult::ready && !f.visible);
    f.writable=false;assert(s.close(b)==HudResult::pending && s.active());
    f.writable=true;assert(s.close(b)==HudResult::ready && f.visible);
    assert(s.open(b)==HudResult::ready);f.visible=true; // external change while open
    assert(s.open(b)==HudResult::ready && !f.visible);
    f.available=false;assert(s.close(b)==HudResult::pending && s.active());
    f.available=true;f.generation++;int writes=f.writes;
    assert(s.close(b)==HudResult::stale && !s.active() && f.writes==writes);
    assert(s.open({})==HudResult::unavailable && !s.active());
    std::cout<<"HUD scope: visible/hidden preservation, repeated open/close, failed read/write and stale owner verified.\n";
}
