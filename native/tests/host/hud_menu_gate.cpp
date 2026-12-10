#include "../../src/hud_menu_gate.h"
#include <cassert>
#include <iostream>
using namespace hfe;
struct Fake {
    bool visible=true,available=true,writable=true;
    std::uint64_t owner=7;
    int writes=0;
    HudBackend backend(){
        return {this,[](void* p)->std::optional<bool>{auto& f=*static_cast<Fake*>(p);if(!f.available)return {};return f.visible;},
        [](void* p,bool v){auto& f=*static_cast<Fake*>(p);++f.writes;if(!f.writable)return false;f.visible=v;return true;},
        [](void* p)->std::optional<std::uint64_t>{auto& f=*static_cast<Fake*>(p);if(!f.available)return {};return f.owner;}};
    }
};
int main(){
    Fake f;auto b=f.backend();HudMenuGate g;
    assert(g.prepare(b,10,HudFrame{10,7,true})==HudMenuResult::wait && !f.visible);
    assert(g.prepare(b,10,HudFrame{10,7,true})==HudMenuResult::wait);
    assert(g.prepare(b,11,HudFrame{11,7,false})==HudMenuResult::wait);
    assert(g.prepare(b,12,HudFrame{12,8,true})==HudMenuResult::wait);
    assert(g.prepare(b,13,HudFrame{13,7,true})==HudMenuResult::capture);
    f.visible=true;
    assert(g.prepare(b,13,HudFrame{13,7,true})==HudMenuResult::wait && !f.visible);
    assert(g.prepare(b,14,HudFrame{14,7,true})==HudMenuResult::capture);
    assert(g.close(b)==HudResult::ready && f.visible);
    f.visible=false;int writes=f.writes;
    assert(g.prepare(b,20)==HudMenuResult::wait);
    assert(g.prepare(b,21,HudFrame{21,7,true})==HudMenuResult::capture);
    assert(g.close(b)==HudResult::ready && !f.visible && writes==f.writes);
    f.visible=true;
    assert(g.prepare(b,30)==HudMenuResult::wait);
    f.writable=false;assert(g.close(b)==HudResult::pending && g.restorePending());
    assert(g.prepare(b,31)==HudMenuResult::wait);
    f.writable=true;assert(g.close(b)==HudResult::ready && f.visible);
    assert(g.prepare(b,40)==HudMenuResult::wait);
    ++f.owner;assert(g.prepare(b,41,HudFrame{41,8,true})==HudMenuResult::wait);
    writes=f.writes;assert(g.close(b)==HudResult::stale && writes==f.writes);
    f.available=false;assert(g.prepare(b,50)==HudMenuResult::fallback);
    assert(g.close(b)==HudResult::ready);
    std::cout<<"HUD menu gate: confirmed post-hide presentation, cancellation, restoration and unsupported fallback verified.\n";
}
