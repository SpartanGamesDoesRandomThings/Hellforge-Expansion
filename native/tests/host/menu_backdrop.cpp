#include <cassert>
#include <cstddef>
#include <initializer_list>
#include <iostream>
#include "hellforge_overlay.h"
#include "../../src/menu_backdrop.inc"
static int liveCalls,frozenCalls,rectCalls;
static HfColour lastFill;
static float right,bottom;
static void reset(){liveCalls=frozenCalls=rectCalls=0;lastFill=0;right=bottom=0;}
int main(){
    HfDraw d{};d.size=sizeof d;d.width=2560;d.height=1080;
    d.backdrop=[](float,float,float){++frozenCalls;};
    d.backdrop_live=[](float,float,float){++liveCalls;};
    d.rect=[](float x,float y,float w,float h,HfColour fill,HfColour,float){++rectCalls;assert(x==0 && y==0);right=w;bottom=h;lastFill=fill;};
    assert(menuBackdropMode(&d,false,false)==MenuBackdropMode::LiveDim);
    assert(menuBackdropMode(&d,false,true)==MenuBackdropMode::Opaque);
    assert(menuBackdropMode(&d,true,false)==MenuBackdropMode::None);
    assert(menuBackdropModeName(MenuBackdropMode::LiveDim)[0]=='l');
    for(int frame=0;frame<60;++frame)assert(drawMenuBackdrop(&d,false,false)==MenuBackdropMode::LiveDim);
    assert(!liveCalls && !frozenCalls && rectCalls==60 && lastFill==HF_RGBA(0,0,0,82) && right==2560 && bottom==1080);
    reset();drawMenuBackdrop(&d,false,true);assert(!liveCalls && !frozenCalls && rectCalls==1 && lastFill==HF_RGBA(14,13,15,255) && right==2560 && bottom==1080);
    for(bool opaque:{false,true}){
        reset();drawMenuBackdrop(&d,true,opaque);assert(!liveCalls && !frozenCalls && !rectCalls);
    }
    for(auto size:{offsetof(HfDraw,backdrop),offsetof(HfDraw,hide_pointer),offsetof(HfDraw,backdrop_live),sizeof d}){
        d.size=static_cast<uint32_t>(size);reset();assert(drawMenuBackdrop(&d,false,false)==MenuBackdropMode::LiveDim);
        assert(!liveCalls && !frozenCalls && rectCalls==1 && lastFill==HF_RGBA(0,0,0,82) && right==2560 && bottom==1080);
    }
    d.backdrop_live=nullptr;reset();assert(drawMenuBackdrop(&d,false,false)==MenuBackdropMode::LiveDim);
    assert(!liveCalls && !frozenCalls && rectCalls==1 && lastFill==HF_RGBA(0,0,0,82));
    d.rect=nullptr;reset();drawMenuBackdrop(&d,false,true);drawMenuBackdrop(&d,false,false);assert(!liveCalls && !frozenCalls && !rectCalls);
    d.width=0;reset();assert(drawMenuBackdrop(&d,false,false)==MenuBackdropMode::None);assert(!liveCalls && !frozenCalls && !rectCalls);
    assert(drawMenuBackdrop(nullptr,false,false)==MenuBackdropMode::None);
    std::cout<<"Menu backdrop: 32% live dim every frame, no capture callbacks, opaque/closing and old-host compatibility verified.\n";
}
