#include "../../src/tactical_map.h"
#include <cassert>
#include <iostream>
using namespace hfe;
struct HfImage {};
static HfImage texture;
static int creates,updates,frees,draws;
static HfRect last;
int main(){
    HfDraw d{};d.size=sizeof d;d.width=1920;d.height=1080;
    d.image_create=[](std::uint32_t w,std::uint32_t h,const void* data)->HfImage*{assert(w==4 && h==2 && data);++creates;return &texture;};
    d.image_update=[](HfImage* i,const void* data){assert(i==&texture && data);++updates;};
    d.image_free=[](HfImage* i){assert(i==&texture);++frees;};
    d.image=[](HfImage* i,const HfRect* rect,const HfRect* part,HfColour tint){assert(i==&texture && !part && tint==HF_RGBA(255,255,255,255));last=*rect;++draws;};
    TacticalMapState s{};s.enabled=s.mission=s.playerActive=s.hudVisible=s.fresh=true;s.nativeMap=MapState::closed;s.missionToken=7;
    unsigned char pixels[32]{};TacticalMapFrame f{pixels,sizeof pixels,4,2,7,1};
    TacticalMapRenderer renderer;
    assert(renderer.draw(&d,s,f) && creates==1 && draws==1);
    assert(last.x0>1500 && last.y0>700 && last.x1<=1920 && last.y1<=1080);
    assert(std::abs((last.x1-last.x0)/(last.y1-last.y0)-2.f)<.001f);
    assert(renderer.draw(&d,s,f) && updates==0 && creates==1);
    ++f.revision;assert(renderer.draw(&d,s,f) && updates==1);
    s.nativeMap=MapState::open;assert(!renderer.draw(&d,s,f) && frees==1);
    s.nativeMap=MapState::unknown;assert(!renderer.draw(&d,s,f) && frees==1);
    s.nativeMap=MapState::closed;assert(renderer.draw(&d,s,f) && creates==2);
    s.editorOpen=true;assert(!renderer.draw(&d,s,f) && frees==2);s.editorOpen=false;
    for(bool TacticalMapState::*flag:{&TacticalMapState::enabled,&TacticalMapState::mission,&TacticalMapState::playerActive,&TacticalMapState::hudVisible,&TacticalMapState::fresh}){
        s.*flag=false;assert(!renderer.draw(&d,s,f));s.*flag=true;
    }
    s.otherMenuOpen=true;assert(!renderer.draw(&d,s,f));s.otherMenuOpen=false;
    f.missionToken=8;assert(!renderer.draw(&d,s,f));f.missionToken=7;
    --f.bytes;assert(!renderer.draw(&d,s,f));++f.bytes;
    HfRect native{1000,600,1400,800};assert(renderer.draw(&d,s,f,&native));
    assert(last.x0==1000 && last.y0==600 && last.x1==1400 && last.y1==800);
    d.size=offsetof(HfDraw,image);assert(!renderer.draw(&d,s,f) && frees==3);
    d.size=sizeof d;assert(renderer.draw(&d,s,f));renderer.release(&d);renderer.release(&d);
    assert(creates==frees);
    std::cout<<"Tactical minimap: passive layout, native-map/HUD/editor gating, stale frame rejection and image cleanup verified.\n";
}
