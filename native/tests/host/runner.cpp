#include <algorithm>
#include <cassert>
#include <string>
#include "hellforge_overlay.h"
static int hoverEnabled=1,runnerEffect=0;
#define ACCENT 0xff0000ff
#define PAPER 0xffffffff
#define VK_SPACE 32
// Win32 headers define these legacy memory-model macros.
#define far
#define near
#include "../../src/runner.inc"
#undef near
#undef far
int main(){
    Runner r;r.reset();assert(!r.playing);r.jump();
    for(int i=0;i<6;++i)r.step(1.f/60);
    float rising=r.velocity;r.jump();assert(r.velocity==rising);
    r.pause();float x=r.obstacle;r.step(.1f);assert(r.obstacle==x);r.pause();
    for(int i=0;i<250&&!r.over;++i)r.step(1.f/60);
    assert(r.over&&!r.playing);r.jump();assert(r.playing&&!r.over);
    r.height=100;r.velocity=0;r.obstacle=60;r.step(.02f);assert(r.score==1&&r.best==1);
    r.step(.02f);assert(r.score==1); // no double scoring
    r.reset();assert(r.best==1);
    r.playing=true;r.kind=Runner::Drone;r.obstacle=126;r.slide();
    for(int i=0;i<40;++i)r.step(1.f/120);
    assert(!r.over&&r.score==1);
    r.reset();r.playing=true;r.kind=Runner::Drone;r.obstacle=126;r.step(.1f);assert(r.over);
    r.reset();r.playing=true;r.kind=Runner::Mine;r.obstacle=126;r.step(.1f);assert(r.over);
    r.reset();r.playing=true;r.score=100;r.spawn();assert(r.obstacle-105>=r.speed()*1.05f);
    assert(r.stage()==21&&r.speed()==520);
    Runner a,b;a.jump();b.jump();
    for(int i=0;i<30;++i)a.step(1.f/60);
    for(int i=0;i<60;++i)b.step(1.f/120);
    assert(a.height==b.height&&a.obstacle==b.obstacle);
}
