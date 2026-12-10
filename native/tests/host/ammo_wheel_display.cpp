#include "../../src/ammo_native_cycle.h"
#include "../../src/ammo_wheel_display.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
int main(){
    assert(cycleBinding({1,8},false).side==1);
    assert(cycleBinding({8,8},true).side==2);
    assert(cycleBinding({1,2},false).side==2);
    assert(cycleBinding({2,1},true).side==2);
    assert(cycleBinding({3,4},true).function==4);
    assert(cycleBinding({4,8},false).side==2);
    // A primary-feed switch is issued once, only on an actual alternate,
    // and only a zero readback authorizes an HFE projectile.
    unsigned presses=0;std::optional<uint32_t> state=1;
    auto press=[&](unsigned type){assert(type==4);++presses;return true;};
    auto primary=[&](unsigned side)->std::optional<uint32_t>{assert(side==0);return 0u;};
    assert(ensurePrimaryFeed(cycleBinding({4,2}),state,press,primary));
    assert(state==0&&presses==1);
    assert(ensurePrimaryFeed(cycleBinding({4,2}),state,press,primary)&&presses==1);
    state=1;
    auto unchanged=[](unsigned)->std::optional<uint32_t>{return 1u;};
    assert(!ensurePrimaryFeed(cycleBinding({4,2}),state,press,unchanged)&&presses==2);
    state.reset();assert(!ensurePrimaryFeed(cycleBinding({4,2}),state,press,primary)&&presses==2);
    assert(ensurePrimaryFeed(cycleBinding({1,2}),state,press,primary)&&presses==2);
    NativeCycle cycle;const auto b=cycleBinding({8,2},false);
    const std::vector<uint32_t> rounds{7,15,40};
    assert(!cycle.update(b,0,rounds,0));
    assert(!cycle.update(b,1,rounds,0));
    assert(cycle.update(b,0,rounds,0)==7);
    assert(!cycle.update(b,0,rounds,7));
    assert(cycle.update(b,1,rounds,7)==15);
    assert(cycle.update(b,0,rounds,15)==40);
    assert(cycle.update(b,1,rounds,40)==0);
    // End of extras normalizes back to primary. Subsequent native
    // 0 -> 1 remains factory alternate, and 1 -> 0 enters the extras.
    cycle.baseline(b,0);
    assert(!cycle.update(b,1,rounds,0));
    assert(cycle.update(b,0,rounds,0)==7);
    cycle.baseline(b,1);
    assert(cycle.update(b,0,rounds,0)==7);
    cycle.baseline(b,0);
    assert(!cycle.update(b,2,rounds,0));
    assert(!cycle.update(b,1,rounds,0));
    assert(cycle.update(b,0,rounds,0)==7);
    cycle.reset();assert(!cycle.update(b,0,rounds,0));
    assert(!cycle.update(b,std::nullopt,rounds,0));
    assert(!cycle.update(b,1,rounds,0));
    EquippedPreview v;v.session=1;v.entity=2;v.resource=3;v.revision=4;v.weapon="Test";
    v.slots=decodeSlots(3,{7,0,15},[](uint32_t){return true;});
    v.extras=v.slots.extras([](uint32_t id){return std::to_string(id);});
    auto d=displayChoices(v);assert(d.entries.size()==3&&d.highlighted==0&&!d.loading);
    assert(d.entries[2].key.value==2);
    v.pendingExtra=15;d=displayChoices(v);assert(d.highlighted==0&&d.loading==2);
    v.activeExtra=7;d=displayChoices(v);assert(d.highlighted==1&&d.loading==2);
    v.pendingExtra=0;v.activeExtra=15;d=displayChoices(v);assert(d.highlighted==2&&!d.loading);
    v.weapon="SG-20 Halt";v.nativeFunctionType=4;v.nativeFunctionValue=1;v.activeExtra=0;
    d=displayChoices(v);assert(d.entries.size()==4&&d.entries[0].name=="Flechette"&&d.entries[1].name=="Stun"&&d.highlighted==1);
    v.activeExtra=15;d=displayChoices(v);assert(d.highlighted==3);
    v.nativeFunctionType=8;
    v.weapon="P-33 Missile Pistol";d=displayChoices(v);assert(d.entries[1].name=="Non-Guided");
    v.weapon="P-92 Warrant";d=displayChoices(v);assert(d.entries[1].name=="Non-Guided");
    v.weapon="StA-X3 W.A.S.P. Launcher";d=displayChoices(v);assert(d.entries[1].name=="Artillery");
    v.nativeFunctionType=4;v.weapon="SG-20 Halt";
    v.activeExtra=0;v.nativeFunctionValue.reset();d=displayChoices(v);assert(!d.highlighted);
    v.nativeFunctionType=0;v.slots.enabled=1;d=displayChoices(v);assert(d.entries.size()==2&&d.highlighted==0);
    v.slots.enabled=0;assert(displayChoices(v).entries.empty());
    DisplayHold hold;Context c{1,3,4,2};
    assert(!hold.update(true,true,0,c,350)); // already held on activation
    assert(!hold.update(false,true,1,c,350));
    assert(!hold.update(true,true,10,c,350));
    assert(!hold.update(true,true,359,c,350));
    assert(hold.update(true,true,360,c,350));
    c.revision++;assert(hold.update(true,true,361,c,350)); // selection changes don't hide display
    c.entity++;assert(!hold.update(true,true,362,c,350));
    assert(!hold.update(true,true,1000,c,350));
    assert(!hold.update(false,true,1001,c,350));
    assert(!hold.update(true,true,1002,c,350));
    assert(hold.update(true,true,1352,c,350));
    assert(!hold.update(true,false,1353,c,350));
    assert(!hold.update(true,true,2000,c,350));
    assert(!hold.update(false,true,2001,c,350));
    assert(!hold.update(true,true,2002,c,350));
    assert(!hold.update(false,true,2050,c,350)); // ordinary reload tap
    std::cout<<"Native cycle and passive display: anchor, hold, focus, slots and effective highlight passed.\n";
}
