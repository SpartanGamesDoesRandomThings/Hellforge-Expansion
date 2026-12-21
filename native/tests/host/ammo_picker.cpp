#include "../../src/ammo_picker.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
int main(){
    EquippedPreview v;
    v.weapon="test";v.entity=7;v.session=1;v.resource=42;v.slots.enabled=3;
    v.extras={{{Origin::extra,1},15,"round A",""},{{Origin::extra,2},21,"round B",""}};
    v.nativeFunctionType=4;
    const auto c=v.context();
    PickerGesture g;
    assert(!g.release(false,true,0,c,350));
    assert(!g.release(true,true,10,c,350));
    assert(!g.release(false,true,100,c,350));
    assert(!g.release(true,true,110,c,350));
    assert(!g.release(true,true,460,c,350));
    assert(g.release(false,true,480,c,350));
    assert(!g.release(false,true,490,c,350));
    assert(!g.release(true,true,500,c,350));
    assert(!g.release(true,true,900,c,350));
    assert(!g.release(false,false,920,c,350));
    auto choices=pickerChoices(v);
    assert(choices.entries.size()==3&&choices.highlighted==0);
    const auto layout=columnLayout(3,{800,400,1000,600},{16,16,1900,1060},1);
    AmmoPicker picker;
    picker.begin(v,0);
    HfInput in{};
    in.pressed=HF_MOUSE_LEFT;in.x=layout.rows[1].left+10;in.y=layout.rows[1].top+10;
    auto req=picker.input(v,choices,layout,in,0);
    assert(req&&v.resolve(*req)==15&&req->entry.key.value==1);
    assert(!picker.input(v,choices,layout,in,0));
    picker.begin(v,0);
    in={};in.wheel=.5f;
    assert(!picker.input(v,choices,layout,in,0)&&picker.cursor==0);
    assert(!picker.input(v,choices,layout,in,0)&&picker.cursor==2);
    in={};in.keys[0]=13;in.key_count=1;
    req=picker.input(v,choices,layout,in,0);
    assert(req&&v.resolve(*req)==21);
    v.activeExtra=15;v.pendingExtra=21;
    choices=pickerChoices(v);
    assert(choices.highlighted==1&&choices.loading==2);
    picker.begin(v,1024);in={};
    assert(!picker.input(v,choices,layout,in,1024)&&picker.open);
    assert(!picker.input(v,choices,layout,in,2)&&picker.cursor==0);
    req=picker.input(v,choices,layout,in,1024);
    assert(req&&v.resolve(*req)==0);
    picker.begin(v,0);in.closing=1;
    assert(!picker.input(v,choices,layout,in,0)&&!picker.open);
    picker.begin(v,0);in={};++v.revision;
    assert(!picker.input(v,choices,layout,in,1024)&&!picker.open);
    picker.begin(v,0);
    assert(!picker.input(v,choices,layout,in,2048)&&!picker.open);
    std::cout<<"Ammo picker hold, click, scroll, controller, cancellation and context checks passed.\n";
}
