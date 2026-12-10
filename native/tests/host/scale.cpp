#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include "hellforge_overlay.h"
static int draw(void*,const HfDraw*,const HfInput*,float);
#include "../../src/scale.inc"
static float expectedX,expectedY;
static bool rendered=false;
static int draw(void*,const HfDraw* d,const HfInput* in,float){
    assert(d->width>=1320 && std::abs(in->x-500)<0.01f && std::abs(in->y-350)<0.01f);
    d->rect(500,350,520,390,0,0,1);rendered=true;return 1;
}
int main(){
    HfDraw host{};host.size=sizeof host;host.height=1080;
    host.rect=[](float x,float y,float,float,HfColour,HfColour,float){
        assert(std::abs(x-expectedX)<0.01f && std::abs(y-expectedY)<0.01f);};
    for(float h:{720.f,900.f,1080.f})for(float w:{1080.f,1440.f,1920.f,2560.f})for(int scale:{75,85,100}){
        host.width=w;host.height=h;scalePercent=scale;float z=std::min({scale/100.f,w/1320.f,h/1080.f});
        expectedX=(w-std::max(1320.f,w)*z)/2+500*z;expectedY=(h-1080*z)/2+350*z;
        HfInput i{};i.x=expectedX;i.y=expectedY;rendered=false;
        assert(scaledDraw(nullptr,&host,&i,0)==1 && rendered);
    }
    std::cout<<"Draw and pointer scaling verified for 36 viewport/scale combinations.\n";
}
