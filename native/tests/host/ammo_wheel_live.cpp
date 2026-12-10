#include "../../src/ammo_wheel_live.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
int main(){
    EquippedPreview v;
    v.session=1;v.resource=22;v.revision=3;v.entity=4;v.weapon="Sample";
    v.slots=decodeSlots(3,{7,0,15},[](uint32_t){return true;});
    v.extras=v.slots.extras([](uint32_t id){return std::to_string(id);});
    LiveLayout layout{{800,440,1000,600},{8,8,1912,1072},1,1920,1080};
    NativeObservation o;
    o.context=v.context();o.solo=o.playerActive=o.focused=o.menuVerified=o.inputRouted=o.editorClosed=true;
    o.wheelTotal=0;o.seconds=1;
    LiveWheel wheel;
    auto open=[&](uint64_t token){o.gesture=token;o.event=MenuEvent::opened;++o.seconds;
        assert(!wheel.update(o,v,layout));assert(wheel.frame());};
    auto scroll=[&](){o.event=MenuEvent::held;*o.wheelTotal-=120;++o.seconds;
        assert(!wheel.update(o,v,layout));};
    auto ack=[&](){auto f=wheel.frame();assert(f);
        assert(wheel.acknowledge(f->presentation,f->gesture,f->context));};
    auto release=[&](){o.event=MenuEvent::released;++o.seconds;return wheel.update(o,v);};
    open(1);ack();scroll();
    assert(wheel.frame()->selection.selected()==1);
    auto unseen=wheel.frame();
    assert(!release()&&!wheel.frame());
    assert(!wheel.acknowledge(unseen->presentation,unseen->gesture,unseen->context));
    open(2);auto old=wheel.frame();scroll();
    assert(!wheel.acknowledge(old->presentation,old->gesture,old->context));
    ack();auto req=release();assert(req&&req->entry.projectile==7&&v.resolve(*req)==7);
    assert(!wheel.frame()&&!release());
    open(3);ack();assert(!release()); // open/release unchanged is a no-op
    open(4);scroll();ack();v.revision++;o.context=v.context();
    assert(!release()&&!wheel.frame());
    open(5);scroll();ack();o.event=MenuEvent::held;
    auto resized=layout;resized.scale=.9f;
    assert(!wheel.update(o,v,resized)&&!wheel.frame());assert(!release());
    open(6);scroll();ack();o.editorClosed=false;
    assert(!release()&&!wheel.frame());o.editorClosed=true;
    o.gesture=7;o.event=MenuEvent::opened;auto small=layout;small.safe.left=799;
    assert(!wheel.update(o,v,small)&&!wheel.frame());
    assert(!wheel.update(o,v,layout)&&!wheel.frame()); // never reopen same cancelled token
    // Pending extra is the current selection: a visible Native return is zero,
    // not an invented native mode or a projectile override.
    v.pendingExtra=15;open(8);assert(wheel.frame()->selection.selected()==2);
    scroll();assert(wheel.frame()->selection.selected()==0);ack();
    req=release();assert(req&&req->entry.projectile==0&&v.resolve(*req)==0);
    v.pendingExtra=0;v.slots.enabled=0;v.extras.clear();++v.revision;o.context=v.context();
    o.gesture=9;o.event=MenuEvent::opened;
    assert(!wheel.update(o,v,layout)&&!wheel.frame());
    std::cout<<"Live ammo wheel: visible confirmation, layout/context cancellation, native return passed.\n";
}
