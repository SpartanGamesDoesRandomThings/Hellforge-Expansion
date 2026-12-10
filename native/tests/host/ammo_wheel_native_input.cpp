#include "../../src/ammo_wheel_native_input.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
int main(){
    const Context c{1,2,3,4};
    const Entry a{{Origin::factory,0},0,"Factory",""},b{{Origin::extra,0},7,"Extra",""};
    const std::vector<Entry> choices{a,b};
    NativeInputAdapter input;
    NativeObservation o{};
    o.context=c;o.gesture=1;o.event=MenuEvent::opened;o.wheelTotal=1200;o.seconds=1;
    input.update(o,choices,a.key);assert(!input.selection().active());
    o.solo=o.playerActive=o.focused=o.menuVerified=o.inputRouted=o.editorClosed=true;
    input.update(o,choices,a.key);assert(!input.selection().active()); // blocked opening not replayed
    o.gesture=2;o.wheelTotal=2400;input.update(o,choices,a.key);
    assert(input.selection().active() && input.selection().selected()==0);
    o.event=MenuEvent::held;o.wheelTotal=2340;input.update(o);
    assert(input.selection().selected()==0);
    o.wheelTotal=2280;input.update(o);assert(input.selection().selected()==1);
    o.event=MenuEvent::released;auto req=input.update(o);
    assert(req && req->entry.key==b.key);
    assert(!input.update(o)); // no repeat request
    o.gesture=3;o.event=MenuEvent::opened;o.wheelTotal=30000;input.update(o,choices,a.key);
    assert(input.selection().selected()==0); // no gameplay scroll carried in
    o.event=MenuEvent::held;o.wheelTotal=29880;input.update(o);
    assert(input.selection().selected()==1);
    o.focused=false;input.update(o);assert(!input.selection().active());
    o.focused=true;o.event=MenuEvent::released;assert(!input.update(o));
    o.gesture=4;o.event=MenuEvent::opened;input.update(o,choices,a.key);
    o.event=MenuEvent::held;o.wheelTotal=INT64_MIN;input.update(o);
    assert(!input.selection().active() && input.status()==AdapterStatus::cancelled);
    o.gesture=5;o.event=MenuEvent::opened;o.wheelTotal.reset();o.controller=0;
    input.update(o,choices,a.key);assert(input.selection().active());
    o.event=MenuEvent::held;o.controller=1;o.seconds=2;input.update(o);
    assert(input.selection().selected()==1);
    o.context.entity++;o.event=MenuEvent::released;assert(!input.update(o));
    o.context=c;o.gesture=6;o.event=MenuEvent::opened;o.controller=0;
    input.update(o,choices,a.key);assert(input.selection().active());
    o.inputRouted=false;o.event=MenuEvent::held;input.update(o);
    assert(!input.selection().active());
    // Clock rollback after a visible selection must cancel, including on release.
    o.inputRouted=true;o.gesture=7;o.event=MenuEvent::opened;o.controller=0;o.seconds=10;
    input.update(o,choices,a.key);assert(input.selection().active());
    o.event=MenuEvent::held;o.controller=1;o.seconds=11;input.update(o);
    assert(input.selection().selected()==1);
    o.event=MenuEvent::released;o.seconds=10;assert(!input.update(o));
    assert(input.status()==AdapterStatus::cancelled);
    // Optional source loss/reconnect cannot create synthetic stick neutrality.
    o.gesture=8;o.event=MenuEvent::opened;o.wheelTotal=120;o.controller=1;o.seconds=12;
    input.update(o,choices,a.key);assert(input.selection().active());
    o.event=MenuEvent::held;o.controller.reset();input.update(o);
    assert(!input.selection().active());
    o.controller=1;o.event=MenuEvent::released;assert(!input.update(o));
    o.gesture=9;o.event=MenuEvent::opened;o.controller=2;
    input.update(o,choices,a.key);assert(!input.selection().active());
    // Reopening with the same token after a blocked frame is prohibited.
    o.controller=0;input.update(o,choices,a.key);assert(!input.selection().active());
    o.gesture=10;input.update(o,choices,a.key);assert(input.selection().active());
    o.event=MenuEvent::held;o.wheelTotal=0;input.update(o);assert(input.selection().selected()==1);
    o.event=MenuEvent::released;o.context.revision++;assert(!input.update(o));
    assert(input.status()==AdapterStatus::cancelled);
    std::cout<<"Ammo wheel native provider: counter baseline, gates, cancellation and release verified.\n";
}
