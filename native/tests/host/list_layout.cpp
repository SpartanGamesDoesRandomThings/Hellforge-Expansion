#include <algorithm>
#include <cassert>
#include <string>
#include <vector>
#include "../../src/list_layout.inc"
int main(){
    for(int groupSize:{1,2,7,20})for(int count=1;count<=56;++count){
        auto group=[&](int i){return std::to_string(i/groupSize);};
        int last=lastListStart(count,group);
        std::vector<bool> reached(count);
        for(int first=0;first<=last;++first){
            float cursor=294,previousBottom=294;
            for(int i=first;i<count;++i){
                bool header;float y;
                if(!layoutRow(i,first,group,cursor,header,y))break;
                assert(y+40<=818 && y-(header?22:0)>=previousBottom);
                reached[i]=true;previousBottom=y+40;
            }
        }
        for(bool seen:reached)assert(seen);
    }

    // Geometry is identical at zero, staged nonzero and reset. An ammo action
    // owns a reserved cell even when disabled. Exercise minimum viewport and
    // the normal and narrow custom tuner columns, with and without merged rows.
    for(float width:{180.f,240.f,320.f,520.f,630.f,960.f,1440.f}){
        const float x=123.f;
        for(bool numeric:{false,true}){
            const auto share=tunerLayout(x,width,numeric,numeric?120.f:232.f,true);
            assert(share.valueEnd>x+share.labelWidth+2);
            assert(share.valueEnd+4*share.stepPitch+share.actionWidth<share.resetX);
            assert(share.actionWidth>2);
        }
        const auto baseline=tunerLayout(x,width,true,0);
        for(int slots:{0,1,2,3,0}){
            (void)slots; // slot count must never enter the geometry calculation
            const auto numeric=tunerLayout(x,width,true,0);
            assert(numeric.valueEnd==baseline.valueEnd && numeric.resetX==baseline.resetX);
            assert(numeric.stepPitch==baseline.stepPitch && numeric.stepButtonWidth>0);
            float end=numeric.valueEnd;
            for(int n=0;n<4;++n){
                float start=numeric.valueEnd+n*numeric.stepPitch;
                assert(start>=end-.001f);
                end=start+numeric.stepButtonWidth;
                const auto fitted=capTunerCell(start,numeric.stepButtonWidth,start+192,-196,numeric.stepButtonWidth*.85f);
                assert(fitted.w>=numeric.stepButtonWidth*.85f-.001f);
                assert(fitted.x+fitted.w<=start+numeric.stepButtonWidth+.001f);
            }
            assert(end<numeric.resetX && numeric.resetX+numeric.resetWidth<=x+width+.001f);
            const auto cycle=tunerLayout(x,width,true,62);
            const float cycleX=cycle.valueEnd+4*cycle.stepPitch;
            assert(cycle.valueEnd>x && cycle.actionWidth>0 && cycleX+cycle.actionWidth<cycle.resetX);
            const auto selector=tunerLayout(x,width,false,56);
            assert(selector.actionWidth>0 && selector.valueEnd+selector.actionWidth<selector.resetX);
            assert(selector.valueEnd>x+selector.labelWidth+2);
            const float valueX=x+selector.labelWidth,valueW=selector.valueEnd-valueX-2;
            const auto fitted=capTunerCell(valueX,valueW,valueX+192,valueW-196,80);
            assert(fitted.w>=std::min(80.f,valueW)-.001f);
            assert(fitted.x+fitted.w<=selector.valueEnd-2+.001f);
            assert(selector.resetX==numeric.resetX);
        }
    }
}
