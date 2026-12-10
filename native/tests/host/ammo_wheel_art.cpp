#include "../../src/ammo_wheel_art.h"
#include <cassert>
#include <iostream>
using namespace ammo_wheel;
int main(){
    Entry e{{Origin::extra,0},7,"Penetrator","AR-23P Liberator Penetrator"};
    const std::set<std::string> verified{e.icon};
    int calls=0;
    assert(eligibleHudSilhouette(11,1,true,e.icon,verified));
    assert(!eligibleHudSilhouette(0,1,true,e.icon,verified));
    assert(!eligibleHudSilhouette(10,4,true,e.icon,verified));
    assert(!eligibleHudSilhouette(11,4,true,e.icon,verified));
    assert(!eligibleHudSilhouette(11,1,false,e.icon,verified));
    assert(!eligibleHudSilhouette(11,1,true,"render-derived",verified));
    assert(drawGameArt(e,verified,[&](int kind,const std::string& key){
        assert(kind==11 && key==e.icon);++calls;return true;
    }) && calls==1);
    calls=0;
    assert(!drawGameArt(e,verified,[&](int kind,const std::string& key){
        assert(kind==11 && key==e.icon);++calls;return false;
    }) && calls==1);
    e.icon="render-derived";calls=0;
    assert(!drawGameArt(e,verified,[&](int,const std::string&){++calls;return true;}) && calls==0);
    e.icon.clear();
    assert(!drawGameArt(e,verified,[&](int,const std::string&){++calls;return true;}) && calls==0);
    auto box=fitArt({10,20,54,40},68,20);
    assert(box.x0==10 && box.x1==54 && box.y0>=20 && box.y1<=40);
    assert(std::abs((box.x1-box.x0)/(box.y1-box.y0)-3.4f)<.001f);
    auto portrait=fitArt({0,0,44,20},10,40);
    assert(portrait.y0==0 && portrait.y1==20 && portrait.x0>=0 && portrait.x1<=44);
    auto invalid=fitArt({0,0,20,20},0,10);assert(invalid.x0==invalid.x1);
    std::cout<<"Ammo wheel: verified HUD-only silhouette lookup, missing-art rejection and aspect fit passed.\n";
}
