#include "../../src/ammo_wheel_snapshot.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
int main(){
    auto known=[](uint32_t n){return n==7||n==40||n==15;};
    auto label=[](uint32_t n){return std::to_string(n);};
    auto s=decodeSlots(3,{0,40,15},known);
    assert((s.cycle()==std::vector<uint32_t>{40,15}));
    auto e=s.extras(label);assert(e.size()==2&&e[0].key.value==1&&e[1].key.value==2);
    auto hidden=decodeSlots(1,{7,40,15},known);
    assert(hidden.configured[2]==15 && hidden.cycle().size()==1);
    auto duplicate=decodeSlots(3,{7,7,15},known);
    assert((duplicate.cycle()==std::vector<uint32_t>{7,15}));
    auto invalid=decodeSlots(3,{1.5,4294967295.,-2},known);
    assert(invalid.cycle().empty());
    auto zero=decodeSlots(0,{7,40,15},known);assert(zero.cycle().empty()&&zero.configured[0]==7);
    EquippedPreview p;assert(!p.available()&&p.choices().empty());
    p.resource=11;p.entity=42;p.revision=1;p.session=1;p.weapon="Halt";p.slots=s;p.extras=e;p.activeExtra=15;
    auto list=p.choices();assert(list.size()==3 && list[1].key.value==1 && list[2].key.value==2);
    assert(p.current()==list[2].key);
    assert(p.resolve({p.context(),list[2]})==15);
    assert(p.resolve({p.context(),list.front()})==0);
    auto forged=list[2];forged.projectile=7;assert(!p.resolve({p.context(),forged}));
    p.activeExtra=99;assert(p.current()==list.front().key);
    p.slots=duplicate;p.extras=duplicate.extras(label);
    list=p.choices();assert(list.size()==3&&list[2].key.value==2);
    std::cout<<"Ammo wheel slots: physical IDs, disabled slot retention, duplicate handling and equipped preview passed.\n";
}
