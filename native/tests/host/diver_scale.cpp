#include "../../src/diver_scale.h"
#include <cassert>
#include <iostream>
using namespace diver_scale;
int main(){
    Plan p;float normal[3]={1,1,1},big[3]={2,2,2},small[3]={.5f,.5f,.5f},bad[3]={1,0,1};
    auto a=nextRequest(0,2,false);
    assert(requestValue(a)==2 && p.observe(0,1,1,normal)==Decision::Idle);
    assert(p.observe(a,1,1,normal)==Decision::Write);
    assert(p.observe(a,1,1,big)==Decision::Confirmed);
    assert(p.observe(a,1,1,normal)==Decision::Conflict);
    auto b=nextRequest(a,.5f,false);
    assert(p.observe(b,1,1,big)==Decision::Write);
    assert(p.observe(b,1,1,small)==Decision::Confirmed);
    assert(p.observe(b,2,2,normal)==Decision::Write); // replacement avatar
    assert(p.observe(b,2,2,small)==Decision::Confirmed);
    auto reset=nextRequest(b,1,true);assert(requestValue(reset)==-1);
    assert(p.observe(reset,2,2,small)==Decision::Write);
    assert(p.observe(reset,2,2,normal)==Decision::Confirmed);
    assert(p.observe(reset,3,3,big)==Decision::Released); // do not resize later avatars on reset
    auto c=nextRequest(reset,2,false);
    assert(p.observe(c,3,3,bad)==Decision::Invalid);
    for(int n=0;n<3;n++)assert(p.observe(c,3,3,normal)==Decision::Write);
    assert(p.observe(c,3,3,normal)==Decision::Conflict);
    auto d=nextRequest(c,2,false);
    assert(d!=c && p.observe(d,3,3,normal)==Decision::Write);
    assert(!valid(0)&&!valid(11)&&!valid(NAN)&&valid(.05f)&&valid(10));
    std::cout<<"Live model-scale request, reset, replacement avatar and bounded retry checks passed.\n";
}
