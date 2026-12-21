#include "../../src/wheel_lifetime.h"
#include "../../src/weapon_wheel_action.h"
#include "../../src/ammo_picker.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
static void checkNativeWheel(){
    using A=WheelAction;
    A action;
    // Synthetic controller-only mapping. No key, button or timing hints.
    constexpr uintptr_t base=100,owner=200;
    constexpr unsigned index=2*97+19;
    uint8_t held=0;
    auto read=[&](uintptr_t addr,void* dst,size_t n){
        auto put=[&](auto x){assert(n==sizeof x);std::memcpy(dst,&x,n);return true;};
        if(addr==owner+686800){
            uint32_t h[]={owner+695128,0,256,UINT32_MAX,8};
            assert(n==sizeof h);std::memcpy(dst,h,n);return true;
        }
        if(addr>=owner+695128&&addr<owner+695128+256*328){
            std::memset(dst,255,n);
            if(addr==owner+695128){
                uint32_t record[]={2*65536+19,1};
                std::memcpy(dst,record,sizeof record);
            }
            return true;
        }
        if(addr==base+A::labels+4*index)return put(42u);
        if(addr==owner+808+32*index)return put(held);
        if(addr==owner+0xE1AD5)return put(uint8_t(1));
        if(addr==owner+808+32*4)return put(uint8_t(1));
        if(addr==owner+808+32*5)return put(uint8_t(0));
        return false;
    };
    assert(!action.discover(base,owner,read,[](unsigned){return "Quick Weapon Wheel Left";}));
    assert(action.discover(base,owner,read,[](unsigned id){assert(id==42);return "OPEN WEAPON WHEEL";}));
    action.add(4,"Weapon Wheel Up");action.add(5,"Weapon Wheel Down");
    bool down=false,pad=false;unsigned directions=0;
    DisplayHold gate;Context context{1,2,3,4};
    auto tick=[&](){
        bool known=action.sample(owner,read,down,pad,directions);
        return gate.update(down,known,0,context,0);
    };
    assert(!tick()&&pad);
    held=1;assert(tick()&&directions==1);
    held=2;assert(!tick()); // invalid read cancels and requires a fresh edge
    held=1;assert(!tick());
    held=0;assert(!tick());
    held=1;assert(tick());
    held=0;assert(!tick());
    action.add(index+1,"Open Weapon Wheel");
    assert(!action.mapped()&&!action.sample(owner,read,down,pad,directions));
}
int main(){
    checkNativeWheel();
    WheelLifetime gesture;
    using End=WheelLifetime::End;
    gesture.begin(100,4096);
    assert(gesture.tick(116,false,true,4096)==End::none);
    assert(gesture.tick(900,false,true,4096|2)==End::none);
    assert(gesture.tick(2100,false,true,2)==End::released);
    assert(gesture.extended&&gesture.nativeFrames==1);
    gesture.begin(0,1);
    assert(gesture.tick(10,false,false,0)==End::lost);
    gesture.begin(0,1);
    assert(gesture.tick(30000,false,true,1)==End::timeout);
    gesture.begin(0,0);
    assert(gesture.tick(100,true,true,2)==End::none);
    assert(gesture.tick(120,false,true,2)==End::released);
    assert(!gesture.extended&&gesture.nativeFrames==2);

    EquippedPreview v;
    v.session=1;v.resource=2;v.revision=3;v.entity=4;v.weapon="Sample";
    v.slots=decodeSlots(3,{7,0,15},[](uint32_t){return true;});
    v.extras=v.slots.extras([](uint32_t n){return std::to_string(n);});
    Picker picker;
    auto start=[&](unsigned pad=0){assert(picker.open(v,pad));picker.rendered();};
    auto apply=[&](){picker.rendered();auto r=picker.finish(v,true);assert(r);return v.resolve(*r);};
    start();assert(!picker.finish(v,true));
    start();picker.navigate(v.context(),-.5f,0,{});assert(picker.rows(v).highlighted==0);
    picker.navigate(v.context(),-.5f,0,{});assert(apply()==7);
    assert(!picker.finish(v,true));
    start();picker.navigate(v.context(),1,0,{});assert(apply()==15);
    start();picker.navigate(v.context(),-3,0,{});assert(!picker.finish(v,true));
    start(2);picker.navigate(v.context(),0,2,{});assert(picker.rows(v).highlighted==0);
    picker.navigate(v.context(),0,0,{});picker.navigate(v.context(),0,2,{});
    picker.navigate(v.context(),0,2,{});assert(apply()==7);
    v.pendingExtra=15;start();assert(picker.rows(v).loading==2);
    picker.navigate(v.context(),0,0,0);assert(apply()==0);
    v.pendingExtra=0;
    for(int i=0;i<4;++i){
        start();picker.navigate(v.context(),0,0,2);
        if(i==0)++v.revision;
        if(i==1)++v.entity;
        if(i==2)++v.session;
        if(i==3)++v.resource;
        assert(!picker.finish(v,true));
    }
    start();picker.navigate(v.context(),0,0,2);assert(!picker.finish(v,false));
    start();picker.navigate(v.context(),0,0,1);picker.cancel();assert(!picker.finish(v,true));
    assert(picker.open(v,0));picker.navigate(v.context(),1,0,{});assert(!picker.finish(v,true));
    start();picker.navigate(v.context(),0,2,{});assert(!picker.finish(v,true)); // last change never drawn
    v.slots.enabled=0;assert(!picker.open(v,0));
    std::cout<<"Ammo menu navigation, release and cancellation passed.\n";
}
