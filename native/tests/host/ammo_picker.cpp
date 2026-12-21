#include "../../src/ammo_picker.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
int main(){
    EquippedPreview v;
    v.session=1;v.resource=2;v.revision=3;v.entity=4;v.weapon="Sample";
    v.slots=decodeSlots(3,{7,0,15},[](uint32_t){return true;});
    v.extras=v.slots.extras([](uint32_t n){return std::to_string(n);});
    Picker picker;
    auto start=[&](unsigned pad=0){assert(picker.open(v,pad));picker.rendered();};
    auto apply=[&](){auto r=picker.finish(v,true);assert(r);return v.resolve(*r);};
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
    v.slots.enabled=0;assert(!picker.open(v,0));
    assert(!validMenuHold(0)&&!validMenuHold(27)&&!validMenuHold(119)&&!validMenuHold(120));
    assert(validMenuHold('R')&&validMenuHold(268));
    std::cout<<"Ammo menu navigation, release and cancellation passed.\n";
}
