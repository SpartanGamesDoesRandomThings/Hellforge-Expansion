#include "../../src/ammo_wheel_shortcuts.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
int main(){
    EquippedPreview v;
    v.session=1;v.resource=2;v.revision=3;v.entity=4;v.weapon="Sample";
    v.slots=decodeSlots(3,{7,0,15},[](uint32_t){return true;});
    v.extras=v.slots.extras([](uint32_t n){return std::to_string(n);});
    auto first=shortcutRequest(v,1);assert(first&&v.resolve(*first)==7);
    assert(!shortcutRequest(v,2));
    auto third=shortcutRequest(v,3);assert(third&&v.resolve(*third)==15);
    assert(v.resolve(*shortcutRequest(v,0))==0);
    assert(v.resolve(*shortcutRequest(v,cycleShortcut))==7);
    v.pendingExtra=7;assert(v.resolve(*shortcutRequest(v,cycleShortcut))==15);
    v.pendingExtra=15;assert(v.resolve(*shortcutRequest(v,cycleShortcut))==0);
    ++v.revision;assert(!v.resolve(*first));
    v.slots=decodeSlots(3,{7,7,15},[](uint32_t){return true;});
    v.extras=v.slots.extras([](uint32_t n){return std::to_string(n);});
    assert(!shortcutRequest(v,2)); // duplicate payload must not redirect a binding
    v.slots.enabled=0;assert(!shortcutRequest(v,1)&&!shortcutRequest(v,0));
    assert(!validShortcut(0)&&!validShortcut(27)&&!validShortcut(119)&&!validShortcut(120));
    assert(validShortcut('K')&&validShortcut(5)&&validShortcut(271));
    ShortcutEdges edges;ShortcutKeys keys{'K','L','M',256,121};
    std::array<bool,shortcutCount> levels{};
    assert(!edges.update(keys,levels,true));
    levels[1]=true;assert(edges.update(keys,levels,true)==1);
    assert(!edges.update(keys,levels,true));
    assert(!edges.update(keys,levels,false));assert(!edges.update(keys,levels,true));
    levels[1]=false;assert(!edges.update(keys,levels,true));
    levels[1]=true;assert(edges.update(keys,levels,true)==1);
    levels.fill(false);edges.update(keys,levels,true);
    keys[1]='P';levels[1]=true;assert(!edges.update(keys,levels,true));
    levels.fill(false);edges.update(keys,levels,true);
    levels[0]=levels[3]=true;assert(!edges.update(keys,levels,true));
    std::cout<<"Ammo shortcuts: stable slots, context, bindings and edge isolation passed.\n";
}
