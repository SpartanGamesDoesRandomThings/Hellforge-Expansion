#include <algorithm>
#include <cassert>
#include <cstdint>
#include <string>
#include <vector>
#include "hellforge_overlay.h"
static int hoverEnabled=1,runnerEffect=0;
#define ACCENT 0xff0000ff
#define PAPER 0xffffffff
#define VK_SPACE 32
#include "../../src/helldriver.inc"
static void hit(HellDriver& g,int kind,int lane){
    HellDriver::Target target{lane,kind,HellDriver::carY};
    g.resolve(target);int score=g.score,hull=g.hull;
    g.resolve(target);assert(g.score==score&&g.hull==hull);
}
int main(){
    HellDriver g;assert(!g.playing&&g.hull==3);
    g.move(-1);assert(g.lane==1);g.start();
    for(int i=0;i<5;++i)g.move(-1);assert(g.lane==0);
    for(int i=0;i<5;++i)g.move(1);assert(g.lane==3);
    hit(g,HellDriver::Terminid,3);assert(g.score==100&&g.hull==3);
    hit(g,HellDriver::Automaton,3);assert(g.score==250);
    hit(g,HellDriver::Illuminate,3);assert(g.score==450&&g.kills==3);
    hit(g,HellDriver::Terminid,3);hit(g,HellDriver::Terminid,3);
    assert(g.score==750&&g.multiplier()==2);
    hit(g,HellDriver::Seaf,0);assert(g.saved==1&&g.score==775);
    hit(g,HellDriver::Seaf,3);assert(g.hull==2&&g.combo==0&&g.score==675&&g.friendlyHits==1);
    hit(g,HellDriver::Debris,3);assert(g.hull==1&&g.score==675);
    hit(g,HellDriver::Debris,3);assert(g.over&&!g.playing&&g.hull==0);
    g.start();assert(g.playing&&g.hull==3&&g.score==0&&g.best==775);
    g.pause();float t=g.time;g.step(.1f);g.move(1);assert(g.time==t&&g.lane==1);g.pause();
    for(int i=0;i<1000;++i){
        g.targets.clear();g.spawn();bool used[4]={};
        assert(g.targets.size()<=3);
        for(auto target:g.targets){assert(target.lane>=0&&target.lane<4&&!used[target.lane]);used[target.lane]=true;}
        assert(g.speed()<=400.f&&g.interval()>=.82f);
    }
    g.reset();g.start();g.nextWave=100;
    g.targets.push_back({g.lane,HellDriver::Illuminate,HellDriver::carY-1,false});
    g.step(.1f);assert(g.score==200&&g.targets[0].resolved);
    g.step(.1f);assert(g.score==200);
    HellDriver a,b;a.start();b.start();
    for(int i=0;i<60;++i)a.step(1.f/60);
    for(int i=0;i<120;++i)b.step(1.f/120);
    assert(a.time==b.time&&a.targets.size()==b.targets.size());
    for(unsigned i=0;i<a.targets.size();++i)assert(a.targets[i].y==b.targets[i].y&&a.targets[i].lane==b.targets[i].lane);
}
