#include <algorithm>
#include <cassert>
#include <string>
#include <vector>
#include "hellforge_overlay.h"
static int hoverEnabled=1,runnerEffect=0;
#define ACCENT 0xff0000ff
#define PAPER 0xffffffff
#define VK_SPACE 32
#include "../../src/extraction.inc"
int main(){
    Extraction g;g.boost();g.pause();g.step(.1f);assert(g.altitude==180);
    g.pause();g.step(.1f);assert(g.altitude<180);
    for(int i=0;i<20;++i)g.step(.1f);
    assert(g.over&&!g.playing);
    g.boost();g.gates[0].x=160;g.altitude=70;g.step(.02f);assert(g.over);
    g.boost();
    for(int i=0;i<120*100&&g.score<60&&!g.over;++i){
        auto gate=g.gates.front();
        if(gate.x<68)gate=g.gates[1];
        if(g.altitude>gate.center+15&&g.velocity>0)g.boost();
        g.step(1.f/120);
    }
    assert(g.score==60&&g.opening()==96&&g.speed()==310);
    g.reset();assert(g.best==60&&g.score==0&&g.gates.empty());
}
